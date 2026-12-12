"""PNG texture painting/editing and Wavefront OBJ inspection/editing dialogs."""
from __future__ import annotations
import pathlib, re
from PySide6.QtCore import Qt, QPoint
from PySide6.QtGui import QImage, QPixmap, QPainter, QPen, QColor, QBrush, QAction
from PySide6.QtWidgets import (QDialog,QVBoxLayout,QHBoxLayout,QLabel,QPushButton,QFileDialog,
 QGraphicsView,QGraphicsScene,QGraphicsPixmapItem,QGraphicsItem,QSpinBox,QSlider,QComboBox,
 QColorDialog,QMessageBox,QPlainTextEdit,QSplitter,QTableWidget,QTableWidgetItem,QFormLayout,QLineEdit,QTabWidget)

class PaintView(QGraphicsView):
    def __init__(self, owner, scene):
        super().__init__(scene); self.owner=owner; self.setMouseTracking(True)
    def mousePressEvent(self,e):
        if e.button()==Qt.MouseButton.LeftButton:self.owner.paint_at(self.mapToScene(e.position().toPoint()))
        super().mousePressEvent(e)
    def mouseMoveEvent(self,e):
        if e.buttons() & Qt.MouseButton.LeftButton:self.owner.paint_at(self.mapToScene(e.position().toPoint()))
        super().mouseMoveEvent(e)

class TextureEditor(QDialog):
    """Non-destructive-in-memory PNG editor: paint/erase, alpha, resize, rotate, flip, save."""
    def __init__(self, filename=None, parent=None):
        super().__init__(parent); self.setWindowTitle("FX3 Texture Editor — PNG"); self.resize(1050,760)
        self.image=QImage(); self.path=None; self.color=QColor("#ff3b30"); self.mode="paint"; self.last=None
        root=QVBoxLayout(self); bar=QHBoxLayout()
        for label,fn in [("Open PNG",self.open_image),("New",self.new_image),("Color",self.choose_color),("Rotate 90°",self.rotate),("Flip H",self.flip_h),("Flip V",self.flip_v),("Resize",self.resize_image),("Save",self.save_image),("Save As",self.save_as),("OpenGL View",self.show_gl_view)]:
            b=QPushButton(label);b.clicked.connect(fn);bar.addWidget(b)
        root.addLayout(bar)
        tools=QHBoxLayout();self.tool=QComboBox();self.tool.addItems(["Brush","Eraser"]);self.tool.currentTextChanged.connect(lambda t:setattr(self,"mode","erase" if t=="Eraser" else "paint"));tools.addWidget(QLabel("Tool"));tools.addWidget(self.tool)
        self.size=QSpinBox();self.size.setRange(1,128);self.size.setValue(8);tools.addWidget(QLabel("Brush size"));tools.addWidget(self.size)
        self.zoom=QSlider(Qt.Orientation.Horizontal);self.zoom.setRange(10,400);self.zoom.setValue(100);self.zoom.valueChanged.connect(self.set_zoom);tools.addWidget(QLabel("Zoom"));tools.addWidget(self.zoom)
        tools.addStretch();self.dimensions=QLabel("No image");tools.addWidget(self.dimensions);root.addLayout(tools)
        self.scene=QGraphicsScene(self);self.view=PaintView(self,self.scene);self.view.setBackgroundBrush(QBrush(QColor("#34383e")));self.view.setDragMode(QGraphicsView.DragMode.NoDrag);root.addWidget(self.view,1)
        self.pixitem=None
        if filename:self.load_path(filename)
    def open_image(self):
        p,_=QFileDialog.getOpenFileName(self,"Open Texture","","PNG (*.png);;Images (*.png *.bmp *.jpg *.jpeg *.tif)")
        if p:self.load_path(p)
    def load_path(self,p):
        im=QImage(str(p))
        if im.isNull():QMessageBox.warning(self,"Texture","Could not load image.");return
        self.image=im.convertToFormat(QImage.Format.Format_ARGB32);self.path=pathlib.Path(p);self.refresh()
    def new_image(self):
        w,ok=__import__("PySide6.QtWidgets",fromlist=["QInputDialog"]).QInputDialog.getInt(self,"New Texture","Width (square):",512,1,8192)
        if ok:self.image=QImage(w,w,QImage.Format.Format_ARGB32);self.image.fill(Qt.GlobalColor.transparent);self.path=None;self.refresh()
    def refresh(self):
        self.scene.clear()
        if not self.image.isNull():
            self.pixitem=self.scene.addPixmap(QPixmap.fromImage(self.image));self.scene.setSceneRect(self.pixitem.boundingRect());self.dimensions.setText(f"{self.image.width()} × {self.image.height()} | RGBA")
            self.set_zoom(self.zoom.value())
    def set_zoom(self,v):self.view.resetTransform();self.view.scale(v/100.0,v/100.0)
    def choose_color(self):
        c=QColorDialog.getColor(self.color,self,"Brush Color")
        if c.isValid():self.color=c
    def rotate(self): 
        if not self.image.isNull():self.image=self.image.transformed(__import__("PySide6.QtGui",fromlist=["QTransform"]).QTransform().rotate(90));self.refresh()
    def flip_h(self):
        if not self.image.isNull():self.image=self.image.mirrored(True,False);self.refresh()
    def flip_v(self):
        if not self.image.isNull():self.image=self.image.mirrored(False,True);self.refresh()
    def resize_image(self):
        if self.image.isNull():return
        W=__import__("PySide6.QtWidgets",fromlist=["QInputDialog"]).QInputDialog
        w,ok=W.getInt(self,"Resize","Width:",self.image.width(),1,16384)
        if not ok:return
        h,ok=W.getInt(self,"Resize","Height:",self.image.height(),1,16384)
        if ok:self.image=self.image.scaled(w,h,Qt.AspectRatioMode.IgnoreAspectRatio,Qt.TransformationMode.SmoothTransformation);self.refresh()
    def mouse_point(self,event):
        return self.view.mapToScene(event.position().toPoint())
    def eventFilter(self,obj,event):return super().eventFilter(obj,event)
    def save_image(self):
        if self.path is None:return self.save_as()
        if not self.image.save(str(self.path),"PNG"):QMessageBox.warning(self,"Save","PNG save failed.")
    def save_as(self):
        p,_=QFileDialog.getSaveFileName(self,"Save PNG","","PNG (*.png)")
        if p:
            if not p.lower().endswith(".png"):p+=".png"
            self.path=pathlib.Path(p);self.save_image()

class ObjectEditor(QDialog):
    """Wavefront OBJ source/geometry editor with parse validation and atomic save."""
    def __init__(self,filename=None,parent=None):
        super().__init__(parent);self.setWindowTitle("FX3 Object Editor — OBJ");self.resize(1100,760);self.path=None
        root=QVBoxLayout(self);toolbar=QHBoxLayout()
        for label,fn in [("Open OBJ",self.open_obj),("Validate",self.validate),("Save",self.save),("Save As",self.save_as)]:
            b=QPushButton(label);b.clicked.connect(fn);toolbar.addWidget(b)
        toolbar.addStretch();self.stats=QLabel("No OBJ loaded");toolbar.addWidget(self.stats);root.addLayout(toolbar)
        split=QSplitter();self.source=QPlainTextEdit();self.source.setPlaceholderText("Wavefront OBJ source: v/vt/vn/f/o/g/usemtl...")
        self.table=QTableWidget(0,4);self.table.setHorizontalHeaderLabels(["Vertex #","X","Y","Z"]);split.addWidget(self.source);split.addWidget(self.table);split.setSizes([700,350]);root.addWidget(split,1)
        self.source.textChanged.connect(self.update_stats)
        if filename:self.load_path(filename)
    def show_gl_view(self):
        source = self.source.toPlainText().strip()
        if not source:
            QMessageBox.information(self, "OpenGL View", "Open or enter OBJ geometry first.")
            return
        try:
            from .opengl_obj_viewport import ObjViewportDialog
            dialog = ObjViewportDialog(source, self)
            dialog.exec()
        except Exception as exc:
            QMessageBox.critical(self, "OpenGL View", f"Could not launch PyOpenGL viewport: {exc}")
    def open_obj(self):
        p,_=QFileDialog.getOpenFileName(self,"Open Object","","Wavefront OBJ (*.obj)")
        if p:self.load_path(p)
    def load_path(self,p):
        try:self.source.setPlainText(pathlib.Path(p).read_text(encoding="utf-8",errors="replace"));self.path=pathlib.Path(p);self.populate_vertices();self.update_stats()
        except OSError as e:QMessageBox.critical(self,"Open OBJ",str(e))
    def parse(self):
        verts=[];faces=[];errors=[]
        for no,line in enumerate(self.source.toPlainText().splitlines(),1):
            s=line.strip()
            if not s or s.startswith("#"):continue
            parts=s.split()
            if parts[0]=="v":
                if len(parts)<4:errors.append(f"Line {no}: vertex needs 3 coordinates");continue
                try:verts.append(tuple(float(x) for x in parts[1:4]))
                except ValueError:errors.append(f"Line {no}: invalid vertex numeric value")
            elif parts[0]=="f":
                if len(parts)<4:errors.append(f"Line {no}: face needs >=3 vertices");continue
                for token in parts[1:]:
                    try:
                        idx=int(token.split("/")[0]);idx=idx if idx>0 else len(verts)+idx+1
                        if idx<1 or idx>len(verts):raise ValueError
                    except ValueError:errors.append(f"Line {no}: face index '{token}' out of range")
                faces.append(parts[1:])
        return verts,faces,errors
    def populate_vertices(self):
        verts,_,_=self.parse();self.table.setRowCount(len(verts))
        for i,v in enumerate(verts):
            for j,val in enumerate((i+1,*v)):self.table.setItem(i,j,QTableWidgetItem(str(val)))
    def update_stats(self):
        v,f,e=self.parse();self.stats.setText(f"{len(v)} vertices | {len(f)} faces | {len(e)} parse errors")
    def validate(self):
        v,f,e=self.parse()
        if e:QMessageBox.warning(self,"OBJ Validation","\n".join(e[:30]))
        else:QMessageBox.information(self,"OBJ Validation",f"Valid basic OBJ geometry: {len(v)} vertices, {len(f)} faces.")
    def save(self):
        if self.path is None:return self.save_as()
        try:
            tmp=self.path.with_suffix(self.path.suffix+".tmp");tmp.write_text(self.source.toPlainText(),encoding="utf-8");tmp.replace(self.path);self.populate_vertices();self.update_stats()
        except OSError as e:QMessageBox.critical(self,"Save OBJ",str(e))
    def save_as(self):
        p,_=QFileDialog.getSaveFileName(self,"Save OBJ","","Wavefront OBJ (*.obj)")
        if p:
            if not p.lower().endswith(".obj"):p+=".obj"
            self.path=pathlib.Path(p);self.save()
