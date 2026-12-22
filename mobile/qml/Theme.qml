import QtQuick

QtObject {
    property bool dark: ctrl ? ctrl.darkTheme : false

    readonly property color bg: dark ? "#0F172A" : "#F8FAFC"
    readonly property color surface: dark ? "#1E293B" : "#FFFFFF"
    readonly property color surfaceAlt: dark ? "#283548" : "#F1F5F9"
    readonly property color border: dark ? "#334155" : "#CBD5E1"
    readonly property color borderSubtle: dark ? "#1E293B" : "#E2E8F0"
    readonly property color textPrimary: dark ? "#F8FAFC" : "#0F172A"
    readonly property color textSecondary: dark ? "#94A3B8" : "#475569"

    readonly property color accent: dark ? "#60A5FA" : "#2563EB"
    readonly property color accentSoft: dark ? "#1E3A5F" : "#EFF6FF"
    readonly property color violet: dark ? "#A78BFA" : "#7C3AED"
    readonly property color violetSoft: dark ? "#2E1065" : "#F5F3FF"
    readonly property color emerald: dark ? "#34D399" : "#059669"
    readonly property color emeraldSoft: dark ? "#064E3B" : "#ECFDF5"
    readonly property color amber: dark ? "#FBBF24" : "#B45309"
    readonly property color amberSoft: dark ? "#451A03" : "#FFFBEB"
    readonly property color danger: dark ? "#F87171" : "#DC2626"
    readonly property color dangerSoft: dark ? "#450A0A" : "#FEF2F2"

    readonly property color workspaceBg: dark ? "#0B1120" : "#E2E8F0"
    readonly property color pageBg: dark ? "#1E293B" : "#FFFFFF"
    readonly property color pageBorder: dark ? "#475569" : "#94A3B8"
    readonly property color gridMinor: dark ? "#263349" : "#E2E8F0"
    readonly property color gridMajor: dark ? "#334155" : "#CBD5E1"
}
