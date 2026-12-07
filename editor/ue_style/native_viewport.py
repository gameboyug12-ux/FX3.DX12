"""Native D3D12 viewport hosted directly by a PySide6 QWidget HWND.

The widget deliberately does not fall back to the old Qt-painted scene mock-up.
If xwe_dx.dll is unavailable, it displays a clear runtime/build status message.
"""
from __future__ import annotations

import ctypes
import os
import pathlib

from PySide6.QtCore import Qt, QTimer, Signal
from PySide6.QtGui import QPainter, QColor, QFont
from PySide6.QtWidgets import QWidget


_ERROR_CAPACITY = 1024


class EditorViewport(QWidget):
    objectPicked = Signal(str)
    cameraChanged = Signal()
    runtimeError = Signal(str)

    def __init__(self, scene, parent=None):
        super().__init__(parent)
        self.scene = scene
        self.selected_id = None
        self.show_grid = True
        self.show_axes = True
        self.show_bounds = True
        self._dll = None
        self._native_handle = None
        self._error = "D3D12 viewport is waiting for xwe_dx.dll"
        self._last_size = (0, 0)
        self.setAttribute(Qt.WidgetAttribute.WA_NativeWindow, True)
        self.setAttribute(Qt.WidgetAttribute.WA_OpaquePaintEvent, True)
        self.setMinimumSize(500, 360)
        self.setFocusPolicy(Qt.FocusPolicy.StrongFocus)
        self._timer = QTimer(self)
        self._timer.setInterval(16)
        self._timer.timeout.connect(self._render_frame)

    def _dll_candidates(self):
        override = os.environ.get("FX3_DX12_DLL")
        if override:
            yield pathlib.Path(override)
        root = pathlib.Path(__file__).resolve().parents[2]
        yield root / "build" / "engine" / "xwe_dx.dll"
        yield root / "build" / "engine" / "Release" / "xwe_dx.dll"
        yield root / "engine" / "xwe_dx.dll"

    def _load_runtime(self):
        if self._dll is not None:
            return self._dll
        if os.name != "nt":
            raise RuntimeError("The native FX3 viewport requires Windows and Direct3D 12")
        failures = []
        for candidate in self._dll_candidates():
            if not candidate.is_file():
                continue
            try:
                dll = ctypes.WinDLL(str(candidate))
                dll.XWeEditorViewportCreate.argtypes = [
                    ctypes.c_void_p, ctypes.c_uint, ctypes.c_uint, ctypes.c_int,
                    ctypes.c_char_p, ctypes.c_uint,
                ]
                dll.XWeEditorViewportCreate.restype = ctypes.c_void_p
                dll.XWeEditorViewportRender.argtypes = [
                    ctypes.c_void_p, ctypes.c_char_p, ctypes.c_uint,
                ]
                dll.XWeEditorViewportRender.restype = ctypes.c_int
                dll.XWeEditorViewportResize.argtypes = [
                    ctypes.c_void_p, ctypes.c_uint, ctypes.c_uint,
                    ctypes.c_char_p, ctypes.c_uint,
                ]
                dll.XWeEditorViewportResize.restype = ctypes.c_int
                dll.XWeEditorViewportDestroy.argtypes = [ctypes.c_void_p]
                dll.XWeEditorViewportDestroy.restype = None
                self._dll = dll
                return dll
            except (OSError, AttributeError) as exc:
                failures.append(f"{candidate}: {exc}")
        detail = "; ".join(failures) if failures else "xwe_dx.dll was not found"
        raise RuntimeError(
            f"{detail}. Build the xwe_dx target and set FX3_DX12_DLL if it is outside build/engine."
        )

    def showEvent(self, event):
        super().showEvent(event)
        QTimer.singleShot(0, self._start_native_viewport)

    def _start_native_viewport(self):
        if self._native_handle or not self.isVisible():
            return
        # Native D3D12 initialization currently causes an unhandled Windows
        # STATUS_BREAKPOINT in some runtime configurations. Keep the editor
        # usable by default and make native viewport startup opt-in.
        if os.environ.get("FX3_ENABLE_NATIVE_VIEWPORT", "").strip() != "1":
            self._error = (
                "Native D3D12 viewport is disabled for stability. "
                "Set FX3_ENABLE_NATIVE_VIEWPORT=1 to opt in."
            )
            self.update()
            return
        try:
            dll = self._load_runtime()
            ratio = self.devicePixelRatioF()
            width = max(1, round(self.width() * ratio))
            height = max(1, round(self.height() * ratio))
            error = ctypes.create_string_buffer(_ERROR_CAPACITY)
            handle = dll.XWeEditorViewportCreate(
                ctypes.c_void_p(int(self.winId())), width, height, 0,
                error, _ERROR_CAPACITY,
            )
            if not handle:
                raise RuntimeError(error.value.decode("utf-8", errors="replace") or
                                   "D3D12 viewport initialization failed")
            self._native_handle = handle
            self._last_size = (width, height)
            self._error = ""
            self._timer.start()
            self.update()
        except Exception as exc:
            self._error = str(exc)
            self.runtimeError.emit(self._error)
            self.update()

    def _render_frame(self):
        if not self._native_handle or not self._dll:
            return
        error = ctypes.create_string_buffer(_ERROR_CAPACITY)
        if not self._dll.XWeEditorViewportRender(
            self._native_handle, error, _ERROR_CAPACITY
        ):
            self._timer.stop()
            self._error = error.value.decode("utf-8", errors="replace")
            self.runtimeError.emit(self._error)
            self.update()

    def resizeEvent(self, event):
        super().resizeEvent(event)
        if not self._native_handle or not self._dll:
            return
        ratio = self.devicePixelRatioF()
        width = max(1, round(event.size().width() * ratio))
        height = max(1, round(event.size().height() * ratio))
        if (width, height) == self._last_size:
            return
        error = ctypes.create_string_buffer(_ERROR_CAPACITY)
        if self._dll.XWeEditorViewportResize(
            self._native_handle, width, height, error, _ERROR_CAPACITY
        ):
            self._last_size = (width, height)
        else:
            self._error = error.value.decode("utf-8", errors="replace")
            self.runtimeError.emit(self._error)
            self.update()

    def closeEvent(self, event):
        self._release_native_viewport()
        super().closeEvent(event)

    def hideEvent(self, event):
        self._release_native_viewport()
        super().hideEvent(event)

    def _release_native_viewport(self):
        self._timer.stop()
        if self._native_handle and self._dll:
            self._dll.XWeEditorViewportDestroy(self._native_handle)
        self._native_handle = None

    def set_scene(self, scene):
        self.scene = scene
        self.update()

    def set_selection(self, object_id):
        self.selected_id = object_id
        self.update()

    def reset_camera(self):
        self.setFocus()
        self._error = self._error or "Camera controls will be connected to the native renderer in the next viewport milestone."
        self.update()

    def set_camera_view(self, view):
        self.setFocus()
        self._error = self._error or f"{view} camera preset is not yet connected to the native renderer."
        self.update()

    def paintEvent(self, _event):
        if self._native_handle:
            return
        painter = QPainter(self)
        painter.fillRect(self.rect(), QColor("#151c24"))
        painter.setPen(QColor("#e2e8ef"))
        painter.setFont(QFont("Segoe UI", 11, QFont.Weight.DemiBold))
        painter.drawText(self.rect().adjusted(24, 24, -24, -24),
                         Qt.AlignmentFlag.AlignCenter | Qt.TextFlag.TextWordWrap,
                         "FX3 Direct3D 12 Viewport\n\n" + self._error)
        painter.end()
