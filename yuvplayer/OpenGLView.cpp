/*
 * Copyright (c) 2010, Tae-young Jung
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions are met:
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 * 3. All advertising materials mentioning features or use of this software
 *    must display the following acknowledgement:
 *    This product includes software developed by the <organization>.
 * 4. Neither the name of the <organization> nor the
 *    names of its contributors may be used to endorse or promote products
 *    derived from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY <COPYRIGHT HOLDER> ''AS IS'' AND ANY
 * EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
 * WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE
 * DISCLAIMED. IN NO EVENT SHALL <COPYRIGHT HOLDER> BE LIABLE FOR ANY
 * DIRECT, INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES
 * (INCLUDING, BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES;
 * LOSS OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND
 * ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
 * (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS
 * SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

// OpenGLView.cpp : implementation file
//

#include "stdafx.h"
#include "yuvplayer.h"
#include "OpenGLView.h"

#include <gl/gl.h>
#include <math.h>

// COpenGLView

IMPLEMENT_DYNCREATE(COpenGLView, CView)

COpenGLView::COpenGLView()
{
	loaded[0] = FALSE;
	loaded[1] = FALSE;

	width = 0;
	height = 0;
	t_width = 0;
	t_height = 0;

	ratio = 1.0;
	m_scale = 1.0f;
	m_offsetX = 0.0f;
	m_offsetY = 0.0f;
	m_dragging = FALSE;

	im = NULL;

	// Mouse tracking
	m_trackingMouse = FALSE;
	m_savedTitle[0] = L'\0';
	m_warnedTexLimit = FALSE;
}

COpenGLView::~COpenGLView()
{
}

BEGIN_MESSAGE_MAP(COpenGLView, CView)
	ON_WM_CREATE()
	ON_WM_SIZE()
	ON_WM_DESTROY()
	ON_WM_ERASEBKGND()
	ON_WM_MOUSEMOVE()
	ON_WM_LBUTTONDOWN()
	ON_WM_LBUTTONUP()
	ON_WM_CAPTURECHANGED()
	ON_WM_SETCURSOR()
END_MESSAGE_MAP()


// COpenGLView drawing

void COpenGLView::OnDraw(CDC* pDC)
{
	CDocument* pDoc = GetDocument();
	HDC dc = ::GetDC(m_hWnd);

	int i;

	// TODO: add draw code here
	glClear(GL_COLOR_BUFFER_BIT);		// clear screen and depth buffer

	UpdateTransform();

	if (width > 0 && height > 0 && t_width > 0 && t_height > 0)
	{
		// Only the actual image area is valid inside the power-of-two texture
		float u = (float)width / (float)t_width;
		float v = (float)height / (float)t_height;

		glMatrixMode(GL_MODELVIEW);
		glLoadIdentity();
		glTranslatef(m_offsetX, m_offsetY, -10.0f);
		glScalef(m_scale, m_scale, 1.0f);

		for (i = 0 ; i < 2 ; i++)
		{
			if( loaded[i] ){
				glBindTexture( GL_TEXTURE_2D, texture[i]);
				glBegin(GL_QUADS);
					glTexCoord2f( 0.f, 0.f );
					glVertex3i( 0, 0, i);

					glTexCoord2f( 0.f, v );
					glVertex3i( 0, height, i);

					glTexCoord2f( u, v );
					glVertex3i( width, height, i);

					glTexCoord2f( u, 0.f );
					glVertex3i( width, 0, i);
				glEnd();
			}
		}
	}

	SwapBuffers( dc );
	::ReleaseDC( m_hWnd, dc );

}


// COpenGLView diagnostics

#ifdef _DEBUG
void COpenGLView::AssertValid() const
{
	CView::AssertValid();
}

#ifndef _WIN32_WCE
void COpenGLView::Dump(CDumpContext& dc) const
{
	CView::Dump(dc);
}
#endif
#endif //_DEBUG


// COpenGLView message handlers
BOOL COpenGLView::PreCreateWindow(CREATESTRUCT& cs)

{

       // TODO: Modify the Window class or styles here by modifying
       cs.style |= WS_CLIPSIBLINGS | WS_CLIPCHILDREN | CS_OWNDC | CS_DBLCLKS;

       return CView::PreCreateWindow(cs);

}
int COpenGLView::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
	if (CView::OnCreate(lpCreateStruct) == -1)
		return -1;

	// TODO:  Add your specialized creation code here
	int nPixelFormat;					// our pixel format index

	static PIXELFORMATDESCRIPTOR pfd = {
		sizeof(PIXELFORMATDESCRIPTOR),	// size of structure
		1,								// default version
		PFD_DRAW_TO_WINDOW |			// window drawing support
		PFD_SUPPORT_OPENGL |			// OpenGL support
		PFD_DOUBLEBUFFER,				// double buffering support
		PFD_TYPE_RGBA,					// RGBA color mode
		32,								// 32 bit color mode
		0, 0, 0, 0, 0, 0,				// ignore color bits, non-palettized mode
		0,								// no alpha buffer
		0,								// ignore shift bit
		0,								// no accumulation buffer
		0, 0, 0, 0,						// ignore accumulation bits
		0,								// no z-buffer size
		0,								// no stencil buffer
		0,								// no auxiliary buffer
		PFD_MAIN_PLANE,					// main drawing plane
		0,								// reserved
		0, 0, 0 };						// layer masks ignored

	HDC hdc = ::GetDC(m_hWnd);

	nPixelFormat = ChoosePixelFormat(hdc, &pfd);
	BOOL success = SetPixelFormat(hdc, nPixelFormat, &pfd);
	m_hRC = wglCreateContext(hdc);

	wglMakeCurrent(hdc, m_hRC);

	glDisable(GL_DEPTH_TEST);
	glEnable(GL_TEXTURE_2D);

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	glGenTextures( 2, texture );
	glBindTexture(GL_TEXTURE_2D, texture[0] );
	// Magnify keeps hard pixels (pixel inspection); minify uses linear filtering
	// so zoomed-out / fit-to-window views stay readable instead of aliasing.
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

	glBindTexture(GL_TEXTURE_2D, texture[1] );
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

	glClearColor(0,0,0,0);

	return 0;
}

void COpenGLView::OnSize(UINT nType, int cx, int cy)
{
	CView::OnSize(nType, cx, cy);

	// TODO: Add your message handler code here
	glViewport( 0, 0, cx, cy );

    glMatrixMode(GL_PROJECTION);	// set projection matrix current matrix
	glLoadIdentity();
	glOrtho( 0, cx, cy, 0, 0, 100);

	glMatrixMode(GL_MODELVIEW);
	glLoadIdentity();

	UpdateTransform();
	Invalidate(FALSE);
}

void COpenGLView::OnDestroy()
{
	if (m_dragging) {
		m_dragging = FALSE;
		if (::GetCapture() == m_hWnd)
			::ReleaseCapture();
	}

	CView::OnDestroy();

	// TODO: Add your message handler code here
	wglDeleteContext(m_hRC);
}

void COpenGLView::UpdateTransform(void)
{
	CRect rc;
	GetClientRect(&rc);

	float viewW = (float)rc.Width();
	float viewH = (float)rc.Height();
	float drawW = width * m_scale;
	float drawH = height * m_scale;

	if (drawW <= viewW) {
		// Image fits horizontally: center it
		m_offsetX = floorf((viewW - drawW) * 0.5f + 0.5f);
	} else {
		// Larger than the view: clamp pan so all edges remain reachable
		if (m_offsetX > 0.0f) m_offsetX = 0.0f;
		if (m_offsetX < viewW - drawW) m_offsetX = viewW - drawW;
		m_offsetX = floorf(m_offsetX + 0.5f);
		if (m_offsetX > 0.0f) m_offsetX = 0.0f;
		if (m_offsetX < viewW - drawW) m_offsetX = viewW - drawW;
	}

	if (drawH <= viewH) {
		m_offsetY = floorf((viewH - drawH) * 0.5f + 0.5f);
	} else {
		if (m_offsetY > 0.0f) m_offsetY = 0.0f;
		if (m_offsetY < viewH - drawH) m_offsetY = viewH - drawH;
		m_offsetY = floorf(m_offsetY + 0.5f);
		if (m_offsetY > 0.0f) m_offsetY = 0.0f;
		if (m_offsetY < viewH - drawH) m_offsetY = viewH - drawH;
	}
}

void COpenGLView::SetParam(int imageWidth, int imageHeight, int texWidth, int texHeight, float scale)
{
	if (t_width != texWidth || t_height != texHeight) {
		// Texture storage size changed: force a full texture upload
		loaded[0] = FALSE;
		loaded[1] = FALSE;
	}

	width = imageWidth;
	height = imageHeight;
	t_width = texWidth;
	t_height = texHeight;

	m_scale = (scale > 0.0f) ? scale : 1.0f;
	if (m_dragging) {
		m_dragging = FALSE;
		if (::GetCapture() == m_hWnd)
			::ReleaseCapture();
	}

	// Start with the image centered in the view
	CRect rc;
	GetClientRect(&rc);
	m_offsetX = (rc.Width() - width * m_scale) * 0.5f;
	m_offsetY = (rc.Height() - height * m_scale) * 0.5f;

	UpdateTransform();
	Invalidate(FALSE);
}

void COpenGLView::SetScaleAt(float scale, float imageX, float imageY, int viewX, int viewY)
{
	m_scale = (scale > 0.0f) ? scale : 1.0f;
	m_offsetX = (float)viewX - imageX * m_scale;
	m_offsetY = (float)viewY - imageY * m_scale;

	UpdateTransform();
	Invalidate(FALSE);
}

void COpenGLView::ViewToImage(int viewX, int viewY, float* imageX, float* imageY) const
{
	if (m_scale <= 0.0f) {
		if (imageX) *imageX = 0.0f;
		if (imageY) *imageY = 0.0f;
		return;
	}
	if (imageX) *imageX = ((float)viewX - m_offsetX) / m_scale;
	if (imageY) *imageY = ((float)viewY - m_offsetY) / m_scale;
}

BOOL COpenGLView::CanPan(void) const
{
	CRect rc;
	GetClientRect(&rc);
	return (width * m_scale > rc.Width() + 0.5f) ||
	       (height * m_scale > rc.Height() + 0.5f);
}

void COpenGLView::PanBy(float dx, float dy)
{
	if (!CanPan())
		return;

	m_offsetX += dx;
	m_offsetY += dy;

	UpdateTransform();
	Invalidate(FALSE);
}

void COpenGLView::LoadTexture(unsigned char* rgba)
{
	// Store pointer for mouse-over pixel reading
	im = rgba;

	// Check GPU maximum texture size to avoid driver-level failures
	// (e.g. 16384-wide images on GPUs limited to 8192)
	GLint maxTexSize = 0;
	glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTexSize);
	if (maxTexSize > 0 && (t_width > maxTexSize || t_height > maxTexSize)) {
		if (!m_warnedTexLimit) {
			m_warnedTexLimit = TRUE;
			wchar_t msg[256];
			wsprintf(msg, L"Image texture (%d x %d) exceeds the GPU maximum texture size (%d x %d).\n\n"
				L"Please reduce the image size (Size -> Custom).",
				t_width, t_height, (int)maxTexSize, (int)maxTexSize);
			AfxMessageBox(msg, MB_OK | MB_ICONERROR);
		}
		return;
	}
	m_warnedTexLimit = FALSE;

	glBindTexture(GL_TEXTURE_2D, texture[0] );
	if( loaded[0] )
		glTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, t_width, t_height, GL_RGBA, GL_UNSIGNED_BYTE, rgba );
	else {
		glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, t_width, t_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, rgba );
		loaded[0] = TRUE;
	}
	Invalidate(NULL);
}

void COpenGLView::LoadSegmentTexture(unsigned char* segment)
{

	glBindTexture(GL_TEXTURE_2D, texture[1] );
	if( loaded[1] )
		glTexSubImage2D( GL_TEXTURE_2D, 0, 0, 0, t_width, t_height, GL_RGBA, GL_UNSIGNED_BYTE, segment );
	else{
		glTexImage2D( GL_TEXTURE_2D, 0, GL_RGBA, t_width, t_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, segment );
		loaded[1] = TRUE;
	}
	Invalidate(NULL);
}

BOOL COpenGLView::OnEraseBkgnd(CDC* pDC)
{
	// TODO: Add your message handler code here and/or call default

	return TRUE;
	//return CView::OnEraseBkgnd(pDC);
}

void COpenGLView::OnMouseMove(UINT nFlags, CPoint point)
{
	if (!m_trackingMouse) {
		// Request WM_MOUSELEAVE notification
		TRACKMOUSEEVENT tme = { sizeof(TRACKMOUSEEVENT), TME_LEAVE, m_hWnd, 0 };
		::TrackMouseEvent(&tme);
		m_trackingMouse = TRUE;

		// Save original dialog title once
		CWnd* parent = GetParent();
		if (parent) parent->GetWindowText(m_savedTitle, 1024);
	}

	// Drag to pan when the image is larger than the view
	if (m_dragging) {
		CPoint delta = point - m_lastDragPoint;
		m_lastDragPoint = point;
		PanBy((float)delta.x, (float)delta.y);
	}

	// Convert view coordinates to image coordinates using current pan/zoom transform
	if (m_scale > 0.f && width > 0 && height > 0 && t_width > 0 && im != NULL) {
		float fx, fy;
		ViewToImage(point.x, point.y, &fx, &fy);
		int imgX = (int)floorf(fx);
		int imgY = (int)floorf(fy);

		if (imgX >= 0 && imgX < width && imgY >= 0 && imgY < height) {
			__int64 idx = ((__int64)imgY * t_width + imgX) * 4;
			__int64 total = (__int64)t_width * t_height * 4;
			if (idx + 2 < total) {
				wchar_t buf[256];
				// Compact format: "filename (x,y) [R,G,B]"
				wsprintf(buf, L"%s (%d,%d) [%d,%d,%d]",
					m_savedTitle, imgX, imgY, im[idx], im[idx + 1], im[idx + 2]);
				CWnd* parent = GetParent();
				if (parent) parent->SetWindowText(buf);
			}
		}
		else if (m_savedTitle[0] != L'\0') {
			// Outside image (letterbox margin): restore the normal title
			CWnd* parent = GetParent();
			if (parent) parent->SetWindowText(m_savedTitle);
		}
	}

	CView::OnMouseMove(nFlags, point);
}

void COpenGLView::OnLButtonDown(UINT nFlags, CPoint point)
{
	if (CanPan()) {
		SetCapture();
		m_dragging = TRUE;
		m_lastDragPoint = point;
		::SetCursor(::LoadCursor(NULL, IDC_SIZEALL));
	}
	CView::OnLButtonDown(nFlags, point);
}

void COpenGLView::OnLButtonUp(UINT nFlags, CPoint point)
{
	if (m_dragging) {
		m_dragging = FALSE;
		if (::GetCapture() == m_hWnd)
			::ReleaseCapture();
	}
	CView::OnLButtonUp(nFlags, point);
}

void COpenGLView::OnCaptureChanged(CWnd* pWnd)
{
	m_dragging = FALSE;
	CView::OnCaptureChanged(pWnd);
}

BOOL COpenGLView::OnSetCursor(CWnd* pWnd, UINT nHitTest, UINT message)
{
	if (m_dragging)
		::SetCursor(::LoadCursor(NULL, IDC_SIZEALL));
	else if (CanPan())
		::SetCursor(::LoadCursor(NULL, IDC_HAND));
	else
		::SetCursor(::LoadCursor(NULL, IDC_CROSS));
	return TRUE;
}

// Restore original title when mouse leaves the view
// (We handle this via a custom message since MFC doesn't have ON_WM_MOUSELEAVE macro)
LRESULT COpenGLView::WindowProc(UINT message, WPARAM wParam, LPARAM lParam)
{
	if (message == WM_MOUSELEAVE) {
		m_trackingMouse = FALSE;
		if (m_savedTitle[0] != L'\0') {
			CWnd* parent = GetParent();
			if (parent) parent->SetWindowText(m_savedTitle);
		}
	}
	return CView::WindowProc(message, wParam, lParam);
}
