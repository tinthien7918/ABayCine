package com.abaycine.otg

import android.app.PendingIntent
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.graphics.Color
import android.graphics.Typeface
import android.graphics.drawable.GradientDrawable
import android.hardware.usb.UsbDevice
import android.hardware.usb.UsbManager
import android.os.Build
import android.os.Bundle
import android.view.Gravity
import android.view.WindowManager
import android.widget.Button
import android.widget.CheckBox
import android.widget.LinearLayout
import android.widget.RadioButton
import android.widget.RadioGroup
import android.widget.ScrollView
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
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
    private lateinit var statusTv: TextView
    private lateinit var logTv: TextView
    private lateinit var logScroll: ScrollView
    private lateinit var deployBtn: Button
    private lateinit var restoreBtn: Button
    private lateinit var optModsCb: CheckBox
    private lateinit var langGroup: RadioGroup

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
                    refreshUsbStatus()
                }
            }
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        usbManager = getSystemService(Context.USB_SERVICE) as UsbManager
        setContentView(buildUi())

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
        refreshUsbStatus()
        appendLog("ABayCine OTG v5.0-dev ready. Power a7C ON to Live View 3-5s, then plug USB-C OTG.")
    }

    override fun onDestroy() {
        super.onDestroy()
        try { unregisterReceiver(usbReceiver) } catch (_: Exception) {}
    }

    private fun dp(v: Int): Int = (v * resources.displayMetrics.density).toInt()

    private fun roundedBg(fill: Int, stroke: Int = 0, radiusDp: Int = 12): GradientDrawable =
        GradientDrawable().apply {
            setColor(fill)
            cornerRadius = dp(radiusDp).toFloat()
            if (stroke != 0) setStroke(dp(1), stroke)
        }

    private fun buildUi(): LinearLayout {
        val bgObsidian = Color.parseColor("#0B0D11")
        val bgCard = Color.parseColor("#141820")
        val border = Color.parseColor("#232936")
        val gold = Color.parseColor("#E8A838")
        val txtWhite = Color.parseColor("#F8FAFC")
        val txtDim = Color.parseColor("#94A3B8")

        val root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setBackgroundColor(bgObsidian)
            setPadding(dp(18), dp(22), dp(18), dp(18))
        }

        val title = TextView(this).apply {
            text = "ABAYCINE OTG"
            textSize = 22f
            typeface = Typeface.DEFAULT_BOLD
            setTextColor(gold)
        }
        val subtitle = TextView(this).apply {
            text = "Sony α7C FW 2.03 · Zero-PC USB-C Deployer (v5.0-dev)"
            textSize = 13f
            setTextColor(txtDim)
            setPadding(0, dp(2), 0, dp(14))
        }

        statusTv = TextView(this).apply {
            text = "USB: Checking..."
            textSize = 14f
            typeface = Typeface.DEFAULT_BOLD
            setTextColor(txtWhite)
            background = roundedBg(bgCard, border, 10)
            setPadding(dp(14), dp(12), dp(14), dp(12))
        }

        val optCard = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            background = roundedBg(bgCard, border, 10)
            setPadding(dp(14), dp(12), dp(14), dp(12))
            layoutParams = LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
            ).apply { topMargin = dp(12) }
        }

        val langLabel = TextView(this).apply {
            text = "Camera UI Language Pack"
            textSize = 12f
            setTextColor(txtDim)
        }
        langGroup = RadioGroup(this).apply {
            orientation = RadioGroup.HORIZONTAL
            listOf("en" to "English", "vi" to "Tiếng Việt", "zh" to "中文").forEachIndexed { i, (tag, lbl) ->
                addView(RadioButton(this@MainActivity).apply {
                    id = 100 + i
                    this.tag = tag
                    text = lbl
                    setTextColor(txtWhite)
                    isChecked = (i == 0)
                    setPadding(0, 0, dp(14), 0)
                })
            }
        }
        optModsCb = CheckBox(this).apply {
            text = "Include Optional Mods (MenuA7C2, TouchFull, ScreenCal...)"
            setTextColor(txtWhite)
            isChecked = true
        }
        optCard.addView(langLabel)
        optCard.addView(langGroup)
        optCard.addView(optModsCb)

        deployBtn = Button(this).apply {
            text = "DEPLOY PURE RAM (0% FLASH)"
            textSize = 15f
            typeface = Typeface.DEFAULT_BOLD
            setTextColor(Color.parseColor("#0B0D11"))
            background = roundedBg(gold, 0, 10)
            layoutParams = LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(52)
            ).apply { topMargin = dp(14) }
            setOnClickListener { runTask(isRestore = false) }
        }

        restoreBtn = Button(this).apply {
            text = "RESTORE 100% FACTORY STOCK"
            textSize = 13f
            setTextColor(Color.parseColor("#F87171"))
            background = roundedBg(bgCard, Color.parseColor("#7F1D1D"), 10)
            layoutParams = LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, dp(44)
            ).apply { topMargin = dp(10) }
            setOnClickListener { runTask(isRestore = true) }
        }

        val logLbl = TextView(this).apply {
            text = "ACTIVITY LOG"
            textSize = 11f
            setTextColor(txtDim)
            setPadding(0, dp(14), 0, dp(6))
        }

        logTv = TextView(this).apply {
            textSize = 12f
            typeface = Typeface.MONOSPACE
            setTextColor(Color.parseColor("#E2E8F0"))
            setPadding(dp(12), dp(10), dp(12), dp(10))
        }
        logScroll = ScrollView(this).apply {
            background = roundedBg(bgCard, border, 10)
            layoutParams = LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT, 0, 1f
            )
            addView(logTv)
        }

        root.addView(title)
        root.addView(subtitle)
        root.addView(statusTv)
        root.addView(optCard)
        root.addView(deployBtn)
        root.addView(restoreBtn)
        root.addView(logLbl)
        root.addView(logScroll)
        return root
    }

    private fun refreshUsbStatus() {
        val msc = usbManager.deviceList.values.firstOrNull {
            it.vendorId == SonyUsbTransport.SONY_VID && it.productId == SonyUsbTransport.PID_MSC
        }
        val svc = usbManager.deviceList.values.firstOrNull {
            it.vendorId == SonyUsbTransport.SONY_VID && it.productId == SonyUsbTransport.PID_SVC
        }
        runOnUiThread {
            when {
                svc != null -> {
                    statusTv.text = "● Connected: Sony α7C Service Mode (054C:0336)"
                    statusTv.setTextColor(Color.parseColor("#34D399"))
                }
                msc != null -> {
                    statusTv.text = "● Connected: Sony α7C Mass Storage (054C:0D29)"
                    statusTv.setTextColor(Color.parseColor("#E8A838"))
                }
                else -> {
                    statusTv.text = "○ Waiting for Sony α7C via USB-C OTG..."
                    statusTv.setTextColor(Color.parseColor("#94A3B8"))
                }
            }
        }
    }

    private fun appendLog(msg: String) {
        val ts = SimpleDateFormat("HH:mm:ss", Locale.US).format(Date())
        runOnUiThread {
            logTv.append("[$ts] $msg\n")
            logScroll.post { logScroll.fullScroll(ScrollView.FOCUS_DOWN) }
        }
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

    private fun selectedLang(): String {
        val checked = findViewById<RadioButton>(langGroup.checkedRadioButtonId)
        return (checked?.tag as? String) ?: "en"
    }

    private fun runTask(isRestore: Boolean) {
        if (busy) return
        busy = true
        deployBtn.isEnabled = false
        restoreBtn.isEnabled = false
        val lang = selectedLang()
        val includeOpt = optModsCb.isChecked

        thread(name = "abaycine-otg-worker") {
            try {
                val tr = SonyUsbTransport(usbManager, ::requestUsbPermissionSync, ::appendLog)
                val dep = Fw203Deployer(assets, tr, ::appendLog)
                val result = if (isRestore) dep.restoreStock() else dep.deployPureRam(lang, includeOpt)
                appendLog("✓ $result")
            } catch (e: Exception) {
                appendLog("✗ ERROR: ${e.message ?: e.javaClass.simpleName}")
            } finally {
                runOnUiThread {
                    busy = false
                    deployBtn.isEnabled = true
                    restoreBtn.isEnabled = true
                    refreshUsbStatus()
                }
            }
        }
    }
}
