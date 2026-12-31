"""
PlatformIO Pre-Script: schaltet Compiler-Warnungen nur fuer Quelldateien der Bibliothek
WireGuard-ESP32 ab (veraltetes tcpip_adapter.h, fehlende Deklaration in der Bibliothek).
Die Warnungen betreffen fremden Code, den wir nicht aendern - sie wuerden sonst bei jedem
Build eigene, neue Warnungen ueberdecken. Projekt-Code (src/) bleibt unveraendert streng.
"""
Import("env")  # noqa: F821 - von PlatformIO bereitgestellt


def _quiet(env, node):
    if "WireGuard-ESP32" not in node.get_abspath():
        return node
    return env.Object(node, CCFLAGS=env["CCFLAGS"] + ["-w"])


env.AddBuildMiddleware(_quiet)  # noqa: F821
