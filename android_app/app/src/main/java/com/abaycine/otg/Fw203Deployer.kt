package com.abaycine.otg

import android.content.res.AssetManager
import android.util.Base64

/**
 * Pure-RAM Deployer & Stock Restorer for Sony ILCE-7C FW 2.03 over Android USB-C OTG.
 * Mirrors fw203_deployer.py with MD5 verification and 0-byte Flash Pure-RAM safety.
 */
class Fw203Deployer(
    private val assets: AssetManager,
    private val tr: SonyUsbTransport,
    private val log: (String) -> Unit
) {
    companion object {
        const val FW203_VERSION = "39119_08.2026013101"
        val ALL_OPTIONAL_MODS = listOf(
            "MenuA7C2.mod",
            "MenuTouchFull.mod",
            "ScreenCal.mod",
            "SoftSkinMenu.mod",
            "ShutterSound.mod",
            "AspectCrop.mod"
        )
    }

    private val libJitExec: ByteArray by lazy {
        assets.open("payload/libJit_exec.so").use { it.readBytes() }
    }

    private fun readAsset(name: String): ByteArray =
        assets.open("payload/$name").use { it.readBytes() }

    private fun sh(cmd: String, timeoutSec: Int = 25): Pair<Int, String> {
        return try {
            tr.runShell(cmd, libJitExec, timeoutSec)
        } catch (e: Exception) {
            log("USB hiccup (${e.message}), reconnecting...")
            try { tr.closeUsb() } catch (_: Exception) {}
            Thread.sleep(600)
            tr.connect(30)
            tr.runShell(cmd, libJitExec, timeoutSec)
        }
    }

    private fun verifyFw203() {
        val (resp, data) = tr.fileRead("/version.txt")
        val ver = if (resp == 1 && data.isNotEmpty()) {
            data.toString(Charsets.US_ASCII).trim()
        } else {
            sh("cat /version.txt").second.trim()
        }
        if (ver != FW203_VERSION) {
            throw IllegalStateException("Only Sony a7C FW 2.03 ($FW203_VERSION) is supported. Detected: ${ver.ifEmpty { "Unknown" }}")
        }
        log("Verified Sony ILCE-7C FW 2.03 ($ver)")
    }

    private fun writeChecked(remotePath: String, data: ByteArray) {
        val expected = SenserCrypto.md5Hex(data)
        var actual = ""
        if (data.size <= 32768) {
            val (resp, _) = tr.fileWrite(remotePath, data)
            if (resp == 1) {
                val (rc, out) = sh("busybox md5sum $remotePath")
                if (rc == 0) actual = out.trim().split(Regex("\\s+")).firstOrNull().orEmpty()
            }
        }
        if (actual != expected) {
            val b64 = Base64.encodeToString(data, Base64.NO_WRAP)
            val chunkSz = 16384
            var idx = 0
            while (idx < b64.length || (b64.isEmpty() && idx == 0)) {
                val end = minOf(idx + chunkSz, b64.length)
                val chunk = b64.substring(idx, end)
                val redir = if (idx == 0) ">" else ">>"
                val isLast = end >= b64.length
                if (isLast) {
                    val (rc, out) = sh("printf '%s' '$chunk' | busybox base64 -d $redir $remotePath && busybox md5sum $remotePath")
                    if (rc == 0) actual = out.trim().split(Regex("\\s+")).firstOrNull().orEmpty()
                    break
                } else {
                    sh("printf '%s' '$chunk' | busybox base64 -d $redir $remotePath")
                }
                idx = end
            }
        }
        if (actual != expected) {
            throw IllegalStateException("MD5 mismatch at $remotePath: $actual != $expected")
        }
    }

    fun deployPureRam(lang: String = "en", includeOptionalMods: Boolean = true): String {
        tr.connect()
        try {
            verifyFw203()
            sh("mkdir -p /tmp_bt /tmp_bt/mlv2 /tmp_bt/mods")
            val (_, mnt) = sh("mount | grep /tmp_bt || true")
            if (!mnt.contains("/tmp_bt")) {
                sh("mount -t tmpfs -o size=32M tmpfs /tmp_bt && mkdir -p /tmp_bt/mlv2 /tmp_bt/mods")
            }

            val cineLocal = when (lang) {
                "vi" -> "CineA7C_v3_vi.mod"
                "zh" -> "CineA7C_v3_zh.mod"
                else -> "CineA7C_v3.mod"
            }
            val menuLocal = when (lang) {
                "vi" -> "MenuA7C2_vi.mod"
                "zh" -> "MenuA7C2_zh.mod"
                else -> "MenuA7C2.mod"
            }

            val files = mutableListOf(
                "core.bin" to "/tmp_bt/mlv2/core.bin",
                "mlv2.req" to "/tmp_bt/mlv2.req",
                "mlv2_guard_compact.elf" to "/tmp_bt/mlv2_guard",
                "zvc_fl4_fw203.ko" to "/tmp_bt/zvc_fl4.ko",
                "cine_venc_fw203.ko" to "/tmp_bt/cine_venc.ko"
            )
            if (includeOptionalMods) {
                for (m in ALL_OPTIONAL_MODS) {
                    val src = if (m == "MenuA7C2.mod") menuLocal else m
                    files.add(src to "/tmp_bt/mods/$m")
                }
            } else {
                sh("busybox rm -f " + ALL_OPTIONAL_MODS.joinToString(" ") { "/tmp_bt/mods/$it" })
            }
            files.add(cineLocal to "/tmp_bt/mods/CineA7C_v3.mod")

            for ((localName, remotePath) in files) {
                log("Uploading $localName -> $remotePath...")
                writeChecked(remotePath, readAsset(localName))
            }
            sh("busybox chmod 700 /tmp_bt/mlv2_guard")

            log("Loading zvc_fl4.ko (CPU 0)...")
            val (zRc, zOut) = sh("(grep -q '^zvc_fl4 ' /proc/modules || busybox taskset 0x1 insmod /tmp_bt/zvc_fl4.ko) 2>&1; echo RC=\$?")
            if (zRc != 0 || !zOut.contains("RC=0")) throw IllegalStateException("zvc_fl4.ko failed: $zOut")

            log("Loading cine_venc.ko (CPU 0)...")
            val (vRc, vOut) = sh("(grep -q '^cine_venc ' /proc/modules || busybox taskset 0x1 insmod /tmp_bt/cine_venc.ko) 2>&1; echo RC=\$?")
            if (vRc == 0 && vOut.contains("RC=0")) log("cine_venc.ko ready!") else log("Warning cine_venc.ko: ${vOut.trim()}")

            log("Checking mlv2_guard...")
            Thread.sleep(300)
            var (_, chk) = sh("/tmp_bt/mlv2_guard check /tmp_bt/mlv2.req 2>&1")
            if (chk.lowercase().contains("not found")) {
                throw IllegalStateException("Camera rebooted mid-deploy. Unplug USB -> Power ON to Live View 3-5s -> Plug USB-C -> Try again!")
            }
            if (!chk.contains("MLV2_RESULT=0")) {
                Thread.sleep(600)
                chk = sh("/tmp_bt/mlv2_guard check /tmp_bt/mlv2.req 2>&1").second
            }
            if (!chk.contains("MLV2_RESULT=0")) throw IllegalStateException("mlv2_guard check failed: $chk")

            if (chk.contains("STATE hooks=stock")) {
                log("Injecting mlv2 into im.elf...")
                Thread.sleep(500)
                sh(
                    "busybox rm -f /tmp_bt/mlv2_install.rc /tmp_bt/mlv2_install.log; " +
                    "(exec </dev/null >/dev/null 2>&1 3>&- 4>&- 5>&- 6>&- 7>&- 8>&- 9>&-; " +
                    "sleep 1; /tmp_bt/mlv2_guard install /tmp_bt/mlv2.req > /tmp_bt/mlv2_install.log 2>&1; " +
                    "echo \$? > /tmp_bt/mlv2_install.rc) &"
                )
                val deadline = System.currentTimeMillis() + 90_000L
                var rcText = ""
                while (System.currentTimeMillis() < deadline) {
                    Thread.sleep(3000)
                    val out = sh("cat /tmp_bt/mlv2_install.rc 2>/dev/null || true").second.trim()
                    if (out.isNotEmpty() && out.all { it.isDigit() }) {
                        rcText = out; break
                    }
                }
                if (rcText != "0") {
                    val errLog = sh("cat /tmp_bt/mlv2_install.log 2>/dev/null || true").second
                    throw IllegalStateException("mlv2_guard install failed (rc=${rcText.ifEmpty { "timeout" }}): $errLog")
                }
            } else {
                log("mlv2 already active, hot-reloading CineA7C_v3.mod...")
                writeChecked("/tmp_bt/mlv2/reload", "CineA7C_v3.mod\n".toByteArray())
            }
            return "DONE! Unplug USB-C -> press MENU once on camera -> press Trash/C anytime!"
        } finally {
            tr.stopAndClose()
        }
    }

    fun restoreStock(): String {
        tr.connect()
        try {
            verifyFw203()
            log("Surgically removing ABayCine Auto-Boot entry...")
            sh(
                "if [ -f /etc/ld.so.preload ]; then " +
                "grep -v '/setting/a7c_boot/a7c_preload.so' /etc/ld.so.preload > /etc/ld.so.preload.tmp || true; " +
                "if [ -s /etc/ld.so.preload.tmp ]; then " +
                "chmod 644 /etc/ld.so.preload.tmp && mv -f /etc/ld.so.preload.tmp /etc/ld.so.preload; " +
                "else rm -f /etc/ld.so.preload /etc/ld.so.preload.tmp; fi; " +
                "fi; rm -rf /setting/a7c_boot && sync"
            )
            return "Restored 100% factory stock! Power off and pull battery for 5s."
        } finally {
            tr.stopAndClose()
        }
    }
}
