package com.abaycine.otg

import android.annotation.SuppressLint
import android.app.PendingIntent
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.graphics.Color
import android.hardware.usb.UsbDevice
import android.hardware.usb.UsbManager
import android.os.Build
import android.os.Bundle
import android.view.WindowManager
import android.webkit.JavascriptInterface
import android.webkit.WebChromeClient
import android.webkit.WebSettings
import android.webkit.WebView
import androidx.appcompat.app.AppCompatActivity
import org.json.JSONArray
import org.json.JSONObject
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import kotlin.concurrent.thread

class MainActivity : AppCompatActivity() {
    companion object {
        private const val ACTION_USB_PERM = "com.abaycine.otg.USB_PERMISSION"
    }

    private lateinit var usbManager: UsbManager
    private lateinit var webView: WebView

    @Volatile private var busy = false
    @Volatile private var permLatch: CountDownLatch? = null
    @Volatile private var permGranted = false

    private val usbReceiver = object : BroadcastReceiver() {
        override fun onReceive(context: Context, intent: Intent) {
            when (intent.action) {
                ACTION_USB_PERM -> {
                    permGranted = intent.getBooleanExtra(UsbManager.EXTRA_PERMISSION_GRANTED, false)
                    permLatch?.countDown()
                }
                UsbManager.ACTION_USB_DEVICE_ATTACHED, UsbManager.ACTION_USB_DEVICE_DETACHED -> {
                    pushUsbStatus()
                }
            }
        }
    }

    @SuppressLint("SetJavaScriptEnabled")
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        window.statusBarColor = Color.parseColor("#0B0D11")
        window.navigationBarColor = Color.parseColor("#0B0D11")
        usbManager = getSystemService(Context.USB_SERVICE) as UsbManager

        webView = WebView(this).apply {
            setBackgroundColor(Color.parseColor("#0B0D11"))
            settings.javaScriptEnabled = true
            settings.domStorageEnabled = true
            settings.cacheMode = WebSettings.LOAD_NO_CACHE
            webChromeClient = WebChromeClient()
            addJavascriptInterface(AndroidBridge(), "AndroidBridge")
            loadUrl("file:///android_asset/ui_mobile.html")
        }
        setContentView(webView)

        val filter = IntentFilter().apply {
            addAction(ACTION_USB_PERM)
            addAction(UsbManager.ACTION_USB_DEVICE_ATTACHED)
            addAction(UsbManager.ACTION_USB_DEVICE_DETACHED)
        }
        if (Build.VERSION.SDK_INT >= 33) {
            registerReceiver(usbReceiver, filter, Context.RECEIVER_NOT_EXPORTED)
        } else {
            @Suppress("DEPRECATION")
            registerReceiver(usbReceiver, filter)
        }
    }

    override fun onResume() {
        super.onResume()
        pushUsbStatus()
    }

    override fun onDestroy() {
        super.onDestroy()
        try { unregisterReceiver(usbReceiver) } catch (_: Exception) {}
    }

    private fun evalJs(code: String) {
        runOnUiThread { webView.evaluateJavascript(code, null) }
    }

    private fun getUsbStatusJson(): String {
        val svc = usbManager.deviceList.values.firstOrNull {
            it.vendorId == SonyUsbTransport.SONY_VID && it.productId == SonyUsbTransport.PID_SVC
        }
        val msc = usbManager.deviceList.values.firstOrNull {
            it.vendorId == SonyUsbTransport.SONY_VID && it.productId == SonyUsbTransport.PID_MSC
        }
        val obj = JSONObject()
        when {
            svc != null -> {
                obj.put("connected", true); obj.put("pid", "0x0336"); obj.put("mode", "Service Mode")
            }
            msc != null -> {
                obj.put("connected", true); obj.put("pid", "0x0D29"); obj.put("mode", "Mass Storage")
            }
            else -> {
                obj.put("connected", false); obj.put("pid", ""); obj.put("mode", "Disconnected")
            }
        }
        return obj.toString()
    }

    private fun pushUsbStatus() {
        evalJs("window.onUsbStatus && window.onUsbStatus(${getUsbStatusJson()});")
    }

    private fun pushLog(msg: String, kind: String = "info") {
        val ts = SimpleDateFormat("HH:mm:ss", Locale.US).format(Date())
        val line = JSONObject.quote("[$ts] $msg")
        evalJs("window.onLog && window.onLog($line, ${JSONObject.quote(kind)});")
    }

    private fun pushProgress(pct: Int, label: String) {
        evalJs("window.onProgress && window.onProgress($pct, ${JSONObject.quote(label)});")
    }

    private fun pushDone(ok: Boolean, msg: String) {
        evalJs("window.onTaskDone && window.onTaskDone($ok, ${JSONObject.quote(msg)});")
    }

    private fun requestUsbPermissionSync(dev: UsbDevice): Boolean {
        if (usbManager.hasPermission(dev)) return true
        val latch = CountDownLatch(1)
        permLatch = latch
        permGranted = false
        val flags = if (Build.VERSION.SDK_INT >= 31) PendingIntent.FLAG_MUTABLE else 0
        val intent = Intent(ACTION_USB_PERM).setPackage(packageName)
        val pi = PendingIntent.getBroadcast(this, 0, intent, flags)
        usbManager.requestPermission(dev, pi)
        latch.await(30, TimeUnit.SECONDS)
        return permGranted || usbManager.hasPermission(dev)
    }

    inner class AndroidBridge {
        @JavascriptInterface
        fun getUsbStatus(): String = getUsbStatusJson()

        @JavascriptInterface
        fun startDeploy(mode: String, lang: String, modsJson: String) {
            if (busy) return
            busy = true
            val selected = mutableListOf<String>()
            try {
                val arr = JSONArray(modsJson)
                for (i in 0 until arr.length()) selected.add(arr.getString(i))
            } catch (_: Exception) {}

            thread(name = "abaycine-otg-worker") {
                try {
                    val tr = SonyUsbTransport(usbManager, ::requestUsbPermissionSync) { pushLog(it) }
                    val dep = Fw203Deployer(assets, tr, { pushLog(it) }, { p, lbl -> pushProgress(p, lbl) })
                    val res = when (mode) {
                        "autoboot" -> dep.installAutoBoot(lang, selected)
                        "restore" -> dep.restoreStock()
                        else -> dep.deployPureRam(lang, selected)
                    }
                    pushLog("✓ $res", "ok")
                    pushDone(true, res)
                } catch (e: Exception) {
                    val err = e.message ?: e.javaClass.simpleName
                    pushLog("✗ ERROR: $err", "err")
                    pushDone(false, err)
                } finally {
                    busy = false
                    pushUsbStatus()
                }
            }
        }
    }
}
