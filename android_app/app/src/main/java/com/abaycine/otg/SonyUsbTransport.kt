package com.abaycine.otg

import android.hardware.usb.UsbConstants
import android.hardware.usb.UsbDevice
import android.hardware.usb.UsbDeviceConnection
import android.hardware.usb.UsbEndpoint
import android.hardware.usb.UsbInterface
import android.hardware.usb.UsbManager
import java.io.ByteArrayOutputStream
import java.nio.ByteBuffer
import java.nio.ByteOrder

/**
 * Native Android USB Host (OTG) implementation of Sony Senser Auth + Jiritsu Shell
 * for Sony ILCE-7C FW 2.03 (054C:0D29 Mass Storage -> 054C:0336 Service Mode).
 * Requires ZERO root and ZERO Zadig drivers (Android UsbDeviceConnection.claimInterface(force=true)).
 */
class SonyUsbTransport(
    private val usbManager: UsbManager,
    private val requestPermission: (UsbDevice) -> Boolean,
    private val log: (String) -> Unit
) {
    companion object {
        const val SONY_VID = 0x054C
        const val PID_MSC = 0x0D29
        const val PID_SVC = 0x0336
        const val USB_TIMEOUT_MS = 15000
        const val SENSER_MIN_SIZE = 0x200
        const val SENSER_CHUNK_SIZE = 0x8000
        const val SENSER_MAX_SIZE = 0x100000
        const val SENTINEL = "__CAM_DONE__"
    }

    private var conn: UsbDeviceConnection? = null
    private var intf: UsbInterface? = null
    private var epIn: UsbEndpoint? = null
    private var epOut: UsbEndpoint? = null
    private var activePid: Int = 0
    private var seq: Int = 1
    private var jiritsuMounted: Boolean = false

    fun findDevice(pid: Int): UsbDevice? =
        usbManager.deviceList.values.firstOrNull { it.vendorId == SONY_VID && it.productId == pid }

    private fun openUsb(dev: UsbDevice) {
        closeUsb()
        if (!usbManager.hasPermission(dev)) {
            if (!requestPermission(dev)) {
                throw IllegalStateException("USB permission denied for 054C:%04X".format(dev.productId))
            }
        }
        val c = usbManager.openDevice(dev)
            ?: throw IllegalStateException("Failed to open USB device 054C:%04X".format(dev.productId))
        val iface = dev.getInterface(0)
        if (!c.claimInterface(iface, true)) {
            c.close()
            throw IllegalStateException("Failed to claim USB interface 0 on 054C:%04X".format(dev.productId))
        }
        var inEp: UsbEndpoint? = null
        var outEp: UsbEndpoint? = null
        for (i in 0 until iface.endpointCount) {
            val ep = iface.getEndpoint(i)
            if (ep.type == UsbConstants.USB_ENDPOINT_XFER_BULK) {
                if (ep.direction == UsbConstants.USB_DIR_IN && inEp == null) inEp = ep
                if (ep.direction == UsbConstants.USB_DIR_OUT && outEp == null) outEp = ep
            }
        }
        if (inEp == null || outEp == null) {
            c.releaseInterface(iface)
            c.close()
            throw IllegalStateException("Missing bulk endpoints on 054C:%04X".format(dev.productId))
        }
        conn = c
        intf = iface
        epIn = inEp
        epOut = outEp
        activePid = dev.productId
        seq = 1
    }

    fun closeUsb() {
        try { intf?.let { conn?.releaseInterface(it) } } catch (_: Exception) {}
        try { conn?.close() } catch (_: Exception) {}
        conn = null; intf = null; epIn = null; epOut = null; activePid = 0
    }

    fun stopAndClose() {
        try { vendorRequestOut(1, 0xc800, 0x2855) } catch (_: Exception) {}
        closeUsb()
    }

    private fun vendorRequestOut(req: Int, value: Int, index: Int) {
        val c = conn ?: throw IllegalStateException("USB not open")
        // CTRL_OUT (0x00) | CTRL_TYPE_VENDOR (0x40) | CTRL_RECIPIENT_OTHER (0x03) = 0x43
        c.controlTransfer(0x43, req, value, index, null, 0, USB_TIMEOUT_MS)
    }

    private fun bulkWrite(data: ByteArray) {
        val c = conn ?: throw IllegalStateException("USB not open")
        val ep = epOut ?: throw IllegalStateException("No OUT endpoint")
        var off = 0
        while (off < data.size) {
            val len = minOf(data.size - off, 16384)
            val slice = if (off == 0 && len == data.size) data else data.copyOfRange(off, off + len)
            val n = c.bulkTransfer(ep, slice, slice.size, USB_TIMEOUT_MS)
            if (n < 0) throw IllegalStateException("USB bulkWrite failed (rc=$n)")
            off += n
        }
    }

    private fun bulkRead(length: Int): ByteArray {
        val c = conn ?: throw IllegalStateException("USB not open")
        val ep = epIn ?: throw IllegalStateException("No IN endpoint")
        val buf = ByteArray(length)
        val n = c.bulkTransfer(ep, buf, length, USB_TIMEOUT_MS)
        if (n < 0) throw IllegalStateException("USB bulkRead($length) failed (rc=$n)")
        return if (n == length) buf else buf.copyOf(n)
    }

    private fun bulkReadAll(length: Int): ByteArray {
        val out = ByteArrayOutputStream(length)
        while (out.size() < length) {
            val chunk = bulkRead(minOf(length - out.size(), 16384))
            if (chunk.isEmpty()) throw IllegalStateException("USB bulkReadAll EOF")
            out.write(chunk)
        }
        return out.toByteArray()
    }

    private fun sendAuthPacket(cmd: Int, data: ByteArray = ByteArray(0)): Pair<Int, ByteArray> {
        val pkt = ByteBuffer.allocate(516).order(ByteOrder.BIG_ENDIAN)
        pkt.putShort((cmd.inv() and 0xffff).toShort())
        pkt.putShort(0)
        pkt.put(data, 0, minOf(data.size, 512))
        bulkWrite(pkt.array())

        val resp = bulkReadAll(516)
        val bb = ByteBuffer.wrap(resp).order(ByteOrder.BIG_ENDIAN)
        val rCmd = bb.short.toInt() and 0xffff
        val rSalt = bb.short.toInt() and 0xffff
        val ret = ((rCmd.inv() and 0xffff) - rSalt) and 0xffff
        val payload = resp.copyOfRange(4, 516)
        return Pair(ret, payload)
    }

    private fun authenticate() {
        try { vendorRequestOut(1, 0x37ff, 0xd7aa) } catch (_: Exception) {}
        for (i in 0 until 3) {
            val (ret, data) = sendAuthPacket(1)
            if (ret != 2 && ret != 8) throw IllegalStateException("Senser auth invalid response: $ret")
            val keys = if (ret == 2) SenserCrypto.KEYS_SHA1 else SenserCrypto.KEYS_SHA256
            val challenge = if (activePid == PID_SVC) data + keys[i] else data.copyOfRange(0, 4)
            val hash = if (ret == 2) SenserCrypto.sha1Faulty(challenge) else SenserCrypto.sha256(challenge)
            val (ret2, _) = sendAuthPacket(3, byteArrayOf(1) + hash)
            if (ret2 != 4) throw IllegalStateException("Senser auth step 3 failed: $ret2")
        }
        val (ret5, data5) = sendAuthPacket(5)
        if (ret5 != 6) throw IllegalStateException("Senser auth step 5 failed: $ret5")
        val res = data5[0].toInt() and 0xff
        if (res != 1) throw IllegalStateException("Senser auth error code: $res")
    }

    fun connect(timeoutSec: Int = 45) {
        jiritsuMounted = false
        var svc = findDevice(PID_SVC)
        if (svc == null) {
            val msc = findDevice(PID_MSC)
                ?: throw IllegalStateException("Sony a7C not detected via USB-C OTG (expected 054C:0D29 or 054C:0336)")
            log("Found a7C Mass Storage (054C:0D29). Authenticating to enter Service Mode...")
            openUsb(msc)
            authenticate()
            closeUsb()
            log("Waiting for Service Mode (054C:0336)...")
            val deadline = System.currentTimeMillis() + timeoutSec * 1000L
            while (System.currentTimeMillis() < deadline) {
                svc = findDevice(PID_SVC)
                if (svc != null) break
                Thread.sleep(400)
            }
            if (svc == null) throw IllegalStateException("Timed out waiting for Service Mode 054C:0336")
            Thread.sleep(1200)
        }
        log("Found Service Mode (054C:0336). Authenticating...")
        openUsb(svc)
        authenticate()
        log("Service Mode authenticated!")
    }

    fun sendSenserPacket(pFunc: Int, data: ByteArray): Pair<Int, ByteArray> {
        var off = 0
        while (off < data.size) {
            val len = minOf(data.size - off, SENSER_MAX_SIZE)
            val hdr = ByteBuffer.allocate(12).order(ByteOrder.LITTLE_ENDIAN)
            hdr.putInt(data.size - off)
            hdr.putShort(pFunc.toShort())
            hdr.putShort(seq.toShort())
            hdr.put(0); hdr.put(0); hdr.put(0); hdr.put(0)
            bulkWrite(hdr.array() + data.copyOfRange(off, off + len))
            off += len
        }
        val out = ByteArrayOutputStream()
        val minSize = if (activePid == PID_SVC) 0 else SENSER_MIN_SIZE
        var responseCode = 0
        while (true) {
            val extra = maxOf(minSize - 12, 0)
            val d = bulkReadAll(12 + extra)
            val bb = ByteBuffer.wrap(d).order(ByteOrder.LITTLE_ENDIAN)
            val size = bb.int
            bb.short // pFunc
            val rSeq = bb.short.toInt() and 0xffff
            if (rSeq != (seq and 0xffff)) throw IllegalStateException("Wrong senser sequence: $rSeq != $seq")
            bb.get(); bb.get(); bb.get()
            responseCode = bb.get().toInt() and 0xff
            if (d.size > 12) out.write(d, 12, d.size - 12)
            var done = extra
            val dataLen = minOf(size, SENSER_MAX_SIZE)
            var chunkLen = SENSER_CHUNK_SIZE - minSize
            while (done < dataLen) {
                val l = minOf(dataLen - done, chunkLen)
                out.write(bulkReadAll(l))
                done += l
                if ((l and (SENSER_MIN_SIZE - 1)) == 0) {
                    bulkRead(SENSER_MIN_SIZE)
                }
                chunkLen = SENSER_CHUNK_SIZE
            }
            if (size <= SENSER_MAX_SIZE) break
        }
        seq = (seq + 1) and 0xffff
        return Pair(responseCode, out.toByteArray())
    }

    fun jiritsu(cmd: Int, data: ByteArray = ByteArray(0)): Pair<Int, ByteArray> {
        val hdr = ByteBuffer.allocate(4).order(ByteOrder.LITTLE_ENDIAN)
        hdr.putShort(0x1001.toShort())
        hdr.putShort(cmd.toShort())
        val (resp, out) = sendSenserPacket(0x40, hdr.array() + data)
        if (resp != 0 || out.size < 4) return Pair(-1, out)
        val status = ByteBuffer.wrap(out, 0, 4).order(ByteOrder.LITTLE_ENDIAN).int
        return Pair(status, out.copyOfRange(4, out.size))
    }

    private fun selectJiritsu(path: String) =
        jiritsu(15, byteArrayOf(0) + path.toByteArray(Charsets.ISO_8859_1) + byteArrayOf(0))

    fun jiritsuRead(path: String): Pair<Int, ByteArray> {
        selectJiritsu(path)
        return jiritsu(17, byteArrayOf(0, 0xff.toByte(), 0))
    }

    fun jiritsuWrite(path: String, data: ByteArray): Pair<Int, ByteArray> {
        selectJiritsu(path)
        return jiritsu(16, byteArrayOf(0, 0xff.toByte(), 0) + data)
    }

    fun jiritsuDelete(path: String) {
        selectJiritsu(path)
        jiritsu(18, byteArrayOf(0, 0xff.toByte()))
    }

    fun fileRead(path: String): Pair<Int, ByteArray> {
        val raw = path.toByteArray(Charsets.ISO_8859_1)
        val padded = raw + ByteArray(4 - (raw.size % 4))
        val hdr = ByteBuffer.allocate(4).order(ByteOrder.LITTLE_ENDIAN)
        hdr.putShort(2); hdr.putShort(padded.size.toShort())
        return sendSenserPacket(0xff01, hdr.array() + padded)
    }

    fun fileWrite(path: String, data: ByteArray): Pair<Int, ByteArray> {
        val raw = path.toByteArray(Charsets.ISO_8859_1)
        val padded = raw + ByteArray(4 - (raw.size % 4))
        val hdr = ByteBuffer.allocate(4).order(ByteOrder.LITTLE_ENDIAN)
        hdr.putShort(1); hdr.putShort(padded.size.toShort())
        return sendSenserPacket(0xff01, hdr.array() + padded + data)
    }

    fun ensureMount() {
        if (jiritsuMounted) return
        val (st, _) = jiritsuRead("/tmp/jiritsu/tmmc.jit")
        if (st == 0) { jiritsuMounted = true; return }
        jiritsu(0x4002)
        Thread.sleep(600)
        jiritsuMounted = true
    }

    fun runShell(cmd: String, libJitExec: ByteArray, timeoutSec: Int = 25): Pair<Int, String> {
        ensureMount()
        val script = "#!/bin/sh\n$cmd\necho ${SENTINEL}\$?\n"
        try { jiritsuDelete("/tmp/jiritsu/out.txt") } catch (_: Exception) {}
        val (ws, _) = jiritsuWrite("/tmp/jiritsu/run.sh", script.toByteArray(Charsets.UTF_8))
        if (ws != 0) throw IllegalStateException("Failed to write /tmp/jiritsu/run.sh (st=$ws)")

        val (ps, _) = jiritsuWrite("/tmp/jiritsu/libJit.so", libJitExec)
        if (ps != 0) throw IllegalStateException("Failed to trigger libJit.so (st=$ps)")

        Thread.sleep(900)
        val deadline = System.currentTimeMillis() + timeoutSec * 1000L
        var tried = 0
        while (System.currentTimeMillis() < deadline) {
            try {
                val (rs, d) = jiritsuRead("/tmp/jiritsu/out.txt")
                if (rs == 0 && d.isNotEmpty()) {
                    val text = d.toString(Charsets.UTF_8)
                    val idx = text.lastIndexOf(SENTINEL)
                    if (idx >= 0) {
                        val body = text.substring(0, idx)
                        val rc = text.substring(idx + SENTINEL.length).trim().lineSequence().firstOrNull()?.toIntOrNull() ?: 0
                        return Pair(rc, body)
                    }
                }
            } catch (_: Exception) {}
            if (System.currentTimeMillis() > deadline - (timeoutSec - 3) * 1000L && tried < 2) {
                tried++
                try { jiritsuWrite("/tmp/jiritsu/libJit.so", libJitExec + ByteArray(tried * 4)) } catch (_: Exception) {}
                Thread.sleep(900)
            }
            Thread.sleep(450)
        }
        throw IllegalStateException("Shell command timed out after ${timeoutSec}s")
    }
}
