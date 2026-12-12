"""Compatibility-profile OpenGL OBJ viewport powered by PyOpenGL + Qt OpenGL widget.

Supports OBJ vertices/faces, orbit, pan, zoom, wireframe/solid toggle and vertex picking.
This is a preview renderer, independent of the native DX12 runtime.
"""
from __future__ import annotations
import math
from pathlib import Path
from PySide6.QtCore import Qt, QPoint
from PySide6.QtWidgets import QOpenGLWidget, QMessageBox
from PySide6.QtGui import QColor
from OpenGL.GL import *
from OpenGL.GLU import *

class OBJMesh:
    def __init__(self):
        self.vertices=[];self.faces=[]
    @classmethod
    def load(cls,path):
        mesh=cls()
        for line_no,line in enumerate(Path(path).read_text(encoding="utf-8",errors="replace").splitlines(),1):
            s=line.strip()
            if not s or s.startswith("#"):continue
            p=s.split()
            if p[0]=="v" and len(p)>=4:
                try:mesh.vertices.append(tuple(float(x) for x in p[1:4]))
                except ValueError:raise ValueError(f"OBJ line {line_no}: malformed vertex")
            elif p[0]=="f" and len(p)>=4:
                face=[]
                for token in p[1:]:
                    raw=int(token.split("/")[0]);idx=raw-1 if raw>0 else len(mesh.vertices)+raw
                    if idx<0 or idx>=len(mesh.vertices):raise ValueError(f"OBJ line {line_no}: index out of range")
                    face.append(idx)
                mesh.faces.append(face)
        return mesh

class OBJOpenGLViewport(QOpenGLWidget):
    def __init__(self,parent=None):
        super().__init__(parent);self.mesh=OBJMesh();self.path=None
        self.yaw=35.;self.pitch=20.;self.distance=4.;self.pan_x=0.;self.pan_y=0.
        self.wireframe=False;self.last=QPoint();self.selected_vertex=-1
        self.setMinimumSize(420,300);self.setFocusPolicy(Qt.FocusPolicy.StrongFocus)
    def set_obj(self,path):
        try:self.mesh=OBJMesh.load(path);self.path=str(path);self.selected_vertex=-1;self.update()
        except Exception as e:QMessageBox.warning(self,"OBJ Viewport",str(e))
    def initializeGL(self):
        glEnable(GL_DEPTH_TEST);glEnable(GL_CULL_FACE);glCullFace(GL_BACK)
        glEnable(GL_COLOR_MATERIAL);glColorMaterial(GL_FRONT_AND_BACK,GL_AMBIENT_AND_DIFFUSE)
        glClearColor(.105,.12,.14,1.)
    def resizeGL(self,w,h):
        glViewport(0,0,max(1,w),max(1,h));glMatrixMode(GL_PROJECTION);glLoadIdentity()
        gluPerspective(45.,max(1,w)/max(1,h),.01,10000.);glMatrixMode(GL_MODELVIEW)
    def _normalized(self):
        if not self.mesh.vertices:return [],1.
        xs=[v[0] for v in self.mesh.vertices];ys=[v[1] for v in self.mesh.vertices];zs=[v[2] for v in self.mesh.vertices]
        center=((min(xs)+max(xs))/2,(min(ys)+max(ys))/2,(min(zs)+max(zs))/2)
        radius=max((math.dist(v,center) for v in self.mesh.vertices),default=1.) or 1.
        return [tuple((q-center[i])/radius for i,q in enumerate(v)) for v in self.mesh.vertices],radius
    def paintGL(self):
        glClear(GL_COLOR_BUFFER_BIT|GL_DEPTH_BUFFER_BIT);glMatrixMode(GL_MODELVIEW);glLoadIdentity()
        glTranslatef(self.pan_x,self.pan_y,-self.distance);glRotatef(self.pitch,1,0,0);glRotatef(self.yaw,0,1,0)
        verts,_=self._normalized()
        # Ground/grid axes aid spatial orientation.
        glDisable(GL_LIGHTING);glLineWidth(1);glColor3f(.22,.25,.28);glBegin(GL_LINES)
        for i in range(-10,11):
            glVertex3f(i/5.,-1.15,-2);glVertex3f(i/5.,-1.15,2)
            glVertex3f(-2,-1.15,i/5.);glVertex3f(2,-1.15,i/5.)
        glEnd()
        glPolygonMode(GL_FRONT_AND_BACK,GL_LINE if self.wireframe else GL_FILL)
        glColor3f(.55,.72,.88);glBegin(GL_TRIANGLES)
        for face in self.mesh.faces:
            # fan triangulation for convex polygons
            for j in range(1,len(face)-1):
                for idx in (face[0],face[j],face[j+1]):glVertex3f(*verts[idx])
        glEnd();glPolygonMode(GL_FRONT_AND_BACK,GL_FILL)
        if verts:
            glPointSize(8);glColor3f(1.,.65,.2);glBegin(GL_POINTS)
            glVertex3f(*verts[self.selected_vertex]) if 0<=self.selected_vertex<len(verts) else None
            glEnd()
        glFlush()
    def mousePressEvent(self,e):self.last=e.position().toPoint()
    def mouseMoveEvent(self,e):
        p=e.position().toPoint();d=p-self.last
        if e.buttons() & Qt.MouseButton.LeftButton:self.yaw+=d.x()*.6;self.pitch=max(-89,min(89,self.pitch+d.y()*.6))
        elif e.buttons() & Qt.MouseButton.RightButton:self.pan_x+=d.x()/max(1,self.width())*self.distance;self.pan_y-=d.y()/max(1,self.height())*self.distance
        self.last=p;self.update()
    def wheelEvent(self,e):self.distance=max(.15,min(500.,self.distance*(.88 if e.angleDelta().y()>0 else 1.14)));self.update()
    def keyPressEvent(self,e):
        if e.key()==Qt.Key.Key_W:self.wireframe=not self.wireframe;self.update()
        else:super().keyPressEvent(e)
