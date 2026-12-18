package com.Itamadersomajinc.droiddesk.app.ui.theme

import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Shapes
import androidx.compose.material3.Typography
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.font.Font
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import androidx.compose.foundation.shape.RoundedCornerShape
import com.Itamadersomajinc.droiddesk.app.R

val SpaceGroteskFontFamily = FontFamily(
    Font(R.font.space_grotesk, FontWeight.Normal),
    Font(R.font.space_grotesk, FontWeight.SemiBold),
    Font(R.font.space_grotesk, FontWeight.Bold)
)

val PlusJakartaSansFontFamily = FontFamily(
    Font(R.font.plus_jakarta_sans, FontWeight.Normal),
    Font(R.font.plus_jakarta_sans, FontWeight.Medium),
    Font(R.font.plus_jakarta_sans, FontWeight.SemiBold)
)

val JetBrainsMonoFontFamily = FontFamily(
    Font(R.font.jetbrains_mono, FontWeight.Normal),
    Font(R.font.jetbrains_mono, FontWeight.Medium)
)

val DroidDeskEmerald = Color(0xFF30DD81)
val DroidDeskTealDeep = Color(0xFF073B35)
val DroidDeskTealSurface = Color(0xFF0B1412)
val DroidDeskCardSurface = Color(0xFF13201D)
val DroidDeskCardElevated = Color(0xFF1A2B27)
val DroidDeskOutline = Color(0xFF28423C)
val DroidDeskTextPrimary = Color(0xFFEBF5F2)
val DroidDeskTextMuted = Color(0xFF97B3AB)
val DroidDeskAmber = Color(0xFFF4B942)
val DroidDeskCyan = Color(0xFF56D4E8)

private val DroidDeskDarkColorScheme = darkColorScheme(
    primary = DroidDeskEmerald,
    onPrimary = Color(0xFF042616),
    primaryContainer = Color(0xFF0B4E37),
    onPrimaryContainer = Color(0xFFA9F7C9),
    secondary = DroidDeskCyan,
    onSecondary = Color(0xFF04262B),
    secondaryContainer = Color(0xFF103F47),
    onSecondaryContainer = Color(0xFFB5F0FA),
    tertiary = DroidDeskAmber,
    onTertiary = Color(0xFF291C00),
    background = DroidDeskTealSurface,
    onBackground = DroidDeskTextPrimary,
    surface = DroidDeskTealSurface,
    onSurface = DroidDeskTextPrimary,
    surfaceVariant = DroidDeskCardSurface,
    onSurfaceVariant = DroidDeskTextMuted,
    surfaceContainerLow = Color(0xFF0E1816),
    surfaceContainer = DroidDeskCardSurface,
    surfaceContainerHigh = DroidDeskCardElevated,
    outline = DroidDeskOutline,
    outlineVariant = Color(0xFF1D312C),
    error = Color(0xFFFF6B6B),
    onError = Color(0xFF3A0808)
)

val DroidDeskTypography = Typography(
    displaySmall = TextStyle(
        fontFamily = SpaceGroteskFontFamily,
        fontWeight = FontWeight.Bold,
        fontSize = 32.sp,
        lineHeight = 38.sp,
        letterSpacing = (-0.5).sp
    ),
    headlineMedium = TextStyle(
        fontFamily = SpaceGroteskFontFamily,
        fontWeight = FontWeight.Bold,
        fontSize = 24.sp,
        lineHeight = 30.sp
    ),
    titleLarge = TextStyle(
        fontFamily = SpaceGroteskFontFamily,
        fontWeight = FontWeight.SemiBold,
        fontSize = 20.sp,
        lineHeight = 26.sp
    ),
    titleMedium = TextStyle(
        fontFamily = SpaceGroteskFontFamily,
        fontWeight = FontWeight.SemiBold,
        fontSize = 16.sp,
        lineHeight = 22.sp
    ),
    bodyLarge = TextStyle(
        fontFamily = PlusJakartaSansFontFamily,
        fontWeight = FontWeight.Normal,
        fontSize = 15.sp,
        lineHeight = 22.sp
    ),
    bodyMedium = TextStyle(
        fontFamily = PlusJakartaSansFontFamily,
        fontWeight = FontWeight.Normal,
        fontSize = 13.sp,
        lineHeight = 19.sp
    ),
    labelLarge = TextStyle(
        fontFamily = PlusJakartaSansFontFamily,
        fontWeight = FontWeight.SemiBold,
        fontSize = 13.sp,
        lineHeight = 18.sp
    ),
    labelMedium = TextStyle(
        fontFamily = PlusJakartaSansFontFamily,
        fontWeight = FontWeight.Medium,
        fontSize = 11.sp,
        lineHeight = 16.sp
    )
)

val DroidDeskShapes = Shapes(
    small = RoundedCornerShape(10.dp),
    medium = RoundedCornerShape(16.dp),
    large = RoundedCornerShape(22.dp)
)

@Composable
fun DroidDeskTheme(content: @Composable () -> Unit) {
    MaterialTheme(
        colorScheme = DroidDeskDarkColorScheme,
        typography = DroidDeskTypography,
        shapes = DroidDeskShapes,
        content = content
    )
}
