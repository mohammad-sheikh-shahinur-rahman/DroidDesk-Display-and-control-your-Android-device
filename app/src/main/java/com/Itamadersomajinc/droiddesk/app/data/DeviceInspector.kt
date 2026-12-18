package com.Itamadersomajinc.droiddesk.app.data

import android.content.ClipData
import android.content.ClipboardManager
import android.content.Context
import android.content.Intent
import android.content.pm.ApplicationInfo
import android.content.pm.PackageManager
import android.hardware.camera2.CameraCharacteristics
import android.hardware.camera2.CameraManager
import android.hardware.display.DisplayManager
import android.media.MediaCodec
import android.media.MediaCodecInfo
import android.media.MediaCodecList
import android.os.Build
import android.util.DisplayMetrics
import android.view.Display
import com.Itamadersomajinc.droiddesk.app.model.AudioCodecOption
import com.Itamadersomajinc.droiddesk.app.model.CameraSummary
import com.Itamadersomajinc.droiddesk.app.model.CodecEncoderInfo
import com.Itamadersomajinc.droiddesk.app.model.DeviceIdentity
import com.Itamadersomajinc.droiddesk.app.model.DisplaySummary
import com.Itamadersomajinc.droiddesk.app.model.InstalledAppSummary
import com.Itamadersomajinc.droiddesk.app.model.VideoCodecOption
import java.net.Inet4Address
import java.net.NetworkInterface
import java.text.DecimalFormat

object DeviceInspector {

    fun inspectDeviceIdentity(): DeviceIdentity {
        val ips = mutableListOf<String>()
        runCatching {
            val interfaces = NetworkInterface.getNetworkInterfaces()
            while (interfaces != null && interfaces.hasMoreElements()) {
                val iface = interfaces.nextElement()
                if (!iface.isUp || iface.isLoopback) continue
                val addrs = iface.inetAddresses
                while (addrs.hasMoreElements()) {
                    val addr = addrs.nextElement()
                    if (addr is Inet4Address && !addr.isLoopbackAddress) {
                        addr.hostAddress?.let { ips.add(it) }
                    }
                }
            }
        }
        return DeviceIdentity(
            manufacturer = Build.MANUFACTURER,
            brand = Build.BRAND,
            model = Build.MODEL,
            androidRelease = Build.VERSION.RELEASE,
            sdkInt = Build.VERSION.SDK_INT,
            primaryAbi = Build.SUPPORTED_ABIS.firstOrNull() ?: "unknown",
            ipAddresses = ips.distinct()
        )
    }

    @Suppress("DEPRECATION")
    fun inspectDisplays(context: Context): List<DisplaySummary> {
        val dm = context.getSystemService(Context.DISPLAY_SERVICE) as? DisplayManager
            ?: return emptyList()
        return dm.displays.map { display ->
            val metrics = DisplayMetrics()
            display.getRealMetrics(metrics)
            val stateLabel = when (display.state) {
                Display.STATE_ON -> "ON"
                Display.STATE_OFF -> "OFF"
                Display.STATE_DOZE -> "DOZE"
                Display.STATE_DOZE_SUSPEND -> "DOZE_SUSPEND"
                else -> "STATE_${display.state}"
            }
            DisplaySummary(
                displayId = display.displayId,
                name = display.name ?: "Display ${display.displayId}",
                width = metrics.widthPixels,
                height = metrics.heightPixels,
                refreshRate = display.refreshRate,
                densityDpi = metrics.densityDpi,
                stateLabel = stateLabel
            )
        }
    }

    fun inspectEncoders(): List<CodecEncoderInfo> {
        val result = mutableListOf<CodecEncoderInfo>()
        val codecList = MediaCodecList(MediaCodecList.REGULAR_CODECS)
        val codecInfos = codecList.codecInfos

        val targets = listOf(
            Triple(VideoCodecOption.H264.cliName, VideoCodecOption.H264.mimeType, true),
            Triple(VideoCodecOption.H265.cliName, VideoCodecOption.H265.mimeType, true),
            Triple(VideoCodecOption.AV1.cliName, VideoCodecOption.AV1.mimeType, true),
            Triple(AudioCodecOption.OPUS.cliName, AudioCodecOption.OPUS.mimeType, false),
            Triple(AudioCodecOption.AAC.cliName, AudioCodecOption.AAC.mimeType, false),
            Triple(AudioCodecOption.FLAC.cliName, AudioCodecOption.FLAC.mimeType, false)
        )

        for ((cliName, mimeType, isVideo) in targets) {
            for (info in codecInfos) {
                if (!info.isEncoder) continue
                if (!info.supportedTypes.any { it.equals(mimeType, ignoreCase = true) }) continue

                val accel = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
                    when {
                        info.isSoftwareOnly -> "sw"
                        info.isHardwareAccelerated -> "hw"
                        else -> "hybrid"
                    }
                } else {
                    "codec"
                }

                val isVendor = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) info.isVendor else false
                val isAlias = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) info.isAlias else false
                val canonical = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q && isAlias) {
                    info.canonicalName
                } else {
                    null
                }

                result += CodecEncoderInfo(
                    codecName = cliName,
                    isVideo = isVideo,
                    encoderName = info.name,
                    accelerationType = accel,
                    isVendor = isVendor,
                    isAlias = isAlias,
                    canonicalName = canonical
                )
            }
        }
        return result
    }

    fun inspectCameras(context: Context): List<CameraSummary> {
        val cm = context.getSystemService(Context.CAMERA_SERVICE) as? CameraManager
            ?: return emptyList()
        val result = mutableListOf<CameraSummary>()
        runCatching {
            for (id in cm.cameraIdList) {
                val chars = cm.getCameraCharacteristics(id)
                val caps = chars.get(CameraCharacteristics.REQUEST_AVAILABLE_CAPABILITIES) ?: continue
                val backwardCompatible = caps.contains(
                    CameraCharacteristics.REQUEST_AVAILABLE_CAPABILITIES_BACKWARD_COMPATIBLE
                )
                if (!backwardCompatible) continue

                val facing = when (chars.get(CameraCharacteristics.LENS_FACING)) {
                    CameraCharacteristics.LENS_FACING_FRONT -> "front"
                    CameraCharacteristics.LENS_FACING_BACK -> "back"
                    CameraCharacteristics.LENS_FACING_EXTERNAL -> "external"
                    else -> "unknown"
                }

                val activeRect = chars.get(CameraCharacteristics.SENSOR_INFO_ACTIVE_ARRAY_SIZE)
                val sensorSize = if (activeRect != null) {
                    "${activeRect.width()}x${activeRect.height()}"
                } else {
                    "unknown"
                }

                val fpsList = runCatching {
                    chars.get(CameraCharacteristics.CONTROL_AE_AVAILABLE_TARGET_FPS_RANGES)
                        ?.map { it.upper }
                        ?.distinct()
                        ?.sorted()
                        ?.joinToString(", ", "{", "}")
                }.getOrNull() ?: "{}"

                val zoomRange = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
                    runCatching {
                        chars.get(CameraCharacteristics.CONTROL_ZOOM_RATIO_RANGE)?.let { range ->
                            val df = DecimalFormat("#.##")
                            "[${df.format(range.lower)}, ${df.format(range.upper)}]"
                        }
                    }.getOrNull()
                } else {
                    null
                }

                val configs = chars.get(CameraCharacteristics.SCALER_STREAM_CONFIGURATION_MAP)
                val sizes = configs?.getOutputSizes(MediaCodec::class.java)
                    ?.map { "${it.width}x${it.height}" }
                    ?.take(10)
                    ?: emptyList()

                result += CameraSummary(
                    id = id,
                    facing = facing,
                    sensorSize = sensorSize,
                    fpsRanges = fpsList,
                    zoomRange = zoomRange,
                    videoSizes = sizes
                )
            }
        }
        return result
    }

    fun inspectLaunchableApps(context: Context): List<InstalledAppSummary> {
        val pm = context.packageManager
        val intent = Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_LAUNCHER)
        val resolveInfos = if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU) {
            pm.queryIntentActivities(intent, PackageManager.ResolveInfoFlags.of(0))
        } else {
            @Suppress("DEPRECATION")
            pm.queryIntentActivities(intent, 0)
        }
        return resolveInfos
            .mapNotNull { info ->
                val activityInfo = info.activityInfo ?: return@mapNotNull null
                val appInfo = activityInfo.applicationInfo
                val label = info.loadLabel(pm).toString()
                val isSystem = (appInfo.flags and ApplicationInfo.FLAG_SYSTEM) != 0
                InstalledAppSummary(
                    label = label,
                    packageName = activityInfo.packageName,
                    isSystem = isSystem
                )
            }
            .distinctBy { it.packageName }
            .sortedWith(compareBy<InstalledAppSummary> { it.isSystem }.thenBy { it.label.lowercase() })
    }

    fun readClipboard(context: Context): String {
        val cm = context.getSystemService(Context.CLIPBOARD_SERVICE) as? ClipboardManager
            ?: return ""
        val clip = cm.primaryClip ?: return ""
        if (clip.itemCount == 0) return ""
        return clip.getItemAt(0).coerceToText(context)?.toString().orEmpty()
    }

    fun writeClipboard(context: Context, label: String, text: String): Boolean {
        val cm = context.getSystemService(Context.CLIPBOARD_SERVICE) as? ClipboardManager
            ?: return false
        cm.setPrimaryClip(ClipData.newPlainText(label, text))
        return true
    }

    fun launchApp(context: Context, packageName: String): Boolean {
        val intent = context.packageManager.getLaunchIntentForPackage(packageName) ?: return false
        intent.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        return runCatching {
            context.startActivity(intent)
            true
        }.getOrDefault(false)
    }
}
