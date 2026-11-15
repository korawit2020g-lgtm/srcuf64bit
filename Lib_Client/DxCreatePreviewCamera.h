#ifndef DXCREATEPREVIEWCAMERA_H_
#define DXCREATEPREVIEWCAMERA_H_

#include <math.h>

// Pure value-state math, separate from the engine and from persistent character data.
namespace CREATE_PREVIEW
{
    struct ViewVector
    {
        float x, y, z;
        ViewVector(float a=0, float b=0, float c=0) : x(a), y(b), z(c) {}
        ViewVector operator+(const ViewVector& v) const { return ViewVector(x+v.x,y+v.y,z+v.z); }
        ViewVector operator-(const ViewVector& v) const { return ViewVector(x-v.x,y-v.y,z-v.z); }
        ViewVector operator*(float s) const { return ViewVector(x*s,y*s,z*s); }
    };
    inline float ViewLengthSq(const ViewVector& v) { return v.x*v.x+v.y*v.y+v.z*v.z; }
    inline bool ViewFinite(float f) { return f == f && f > -10000000.0f && f < 10000000.0f; }
    inline bool ViewFinite(const ViewVector& v) { return ViewFinite(v.x)&&ViewFinite(v.y)&&ViewFinite(v.z); }
    inline float ViewClamp(float v, float lo, float hi) { return v<lo ? lo : (v>hi ? hi : v); }

    struct ViewPose
    {
        ViewVector from, look, up;
        ViewPose() : from(0,0,-40), look(0,0,0), up(0,1,0) {}
        bool Valid() const
        {
            const ViewVector d = look-from;
            const ViewVector cross(d.y*up.z-d.z*up.y, d.z*up.x-d.x*up.z, d.x*up.y-d.y*up.x);
            return ViewFinite(from) && ViewFinite(look) && ViewFinite(up) &&
                ViewLengthSq(d)>0.0001f && ViewLengthSq(cross)>0.0001f;
        }
    };

    class CameraView
    {
        bool m_ready;
        int m_school, m_key;
        ViewPose m_base, m_start, m_target, m_view;
        ViewVector m_anchor;
        float m_zoom, m_time, m_duration;

        void Begin(const ViewPose& target, float duration)
        {
            m_start = m_view;
            m_target = target;
            m_time = 0;
            m_duration = duration;
        }
        ViewPose ZoomPose() const
        {
            ViewPose result = m_base;
            // Translate eye AND target toward the fixed actor anchor. This keeps
            // authored orientation/composition; TFREE's look point is not an actor pivot.
            const ViewVector offset = (m_anchor-m_base.from)*(1.0f-m_zoom);
            result.from = result.from+offset;
            result.look = result.look+offset;
            return result;
        }
    public:
        CameraView() { Invalidate(); }
        void Invalidate()
        {
            m_ready=false; m_school=-1; m_key=-2;
            m_zoom=1; m_time=0; m_duration=0;
        }
        bool Ready() const { return m_ready; }
        bool Matches(int school, int key) const { return m_ready && m_school==school && m_key==key; }
        const ViewPose& Pose() const { return m_view; }
        float Zoom() const { return m_zoom; }
        bool Select(int school, int key, const ViewPose& base, const ViewVector& anchor)
        {
            if (school<0 || school>=3 || !base.Valid() || !ViewFinite(anchor)) return false;
            const bool snap = !m_ready || m_school!=school;
            m_base=base; m_anchor=anchor; m_school=school; m_key=key; m_zoom=1;
            if (snap) { m_view=base; m_start=base; m_target=base; m_time=0; m_duration=0; }
            else Begin(base,0.35f);
            m_ready=true;
            return true;
        }
        void Wheel(int delta)
        {
            if (!m_ready || m_key<0 || !delta) return;
            const float distance=(float)sqrt(ViewLengthSq(m_anchor-m_base.from));
            // At least 16 world units from the fixed anchor; never move closer if
            // an authored camera is already nearer than that.
            const float minimum=distance>16 ? ViewClamp(16.0f/distance,0.55f,1.0f) : 1.0f;
            const float notches=ViewClamp((float)delta/120.0f,-4.0f,4.0f);
            const float zoom=ViewClamp(m_zoom-notches*0.10f,minimum,1.30f);
            if (zoom==m_zoom) return;
            m_zoom=zoom;
            Begin(ZoomPose(),0.18f);
        }
        void ResetZoom()
        {
            if (!m_ready) return;
            m_zoom=1;
            Begin(m_base,0.25f);
        }
        void Advance(float dt)
        {
            if (!m_ready || !ViewFinite(dt) || dt<=0 || m_duration<=0) return;
            m_time += ViewClamp(dt,0.0f,0.10f);
            if (m_time>=m_duration) { m_view=m_target; m_duration=0; return; }
            const float t=m_time/m_duration;
            const float blend=t*t*(3.0f-2.0f*t);
            ViewPose next;
            next.from=m_start.from+(m_target.from-m_start.from)*blend;
            next.look=m_start.look+(m_target.look-m_start.look)*blend;
            next.up=m_start.up+(m_target.up-m_start.up)*blend;
            // Opposing/broken camera axes must never produce a singular view matrix.
            m_view=next.Valid() ? next : m_target;
        }
    };

    class PreviewPointer
    {
        bool m_allowedLast, m_armed, m_dragging;
        int m_lastX;
    public:
        PreviewPointer() { Cancel(); }
        void Cancel() { m_allowedLast=false; m_armed=false; m_dragging=false; m_lastX=0; }
        bool Dragging() const { return m_dragging; }
        float Update(bool allowed, bool fresh, bool pressed, bool held, int x, int width, int wheel, int& zoomDelta)
        {
            zoomDelta=0;
            if (!allowed || width<=0) { Cancel(); return 0; }
            const bool stable=m_allowedLast;
            m_allowedLast=true;
            if (stable && fresh) zoomDelta=wheel;
            if (!held) { m_dragging=false; m_armed=true; return 0; }
            if (stable && fresh && pressed && m_armed)
            {
                m_dragging=true; m_armed=false; m_lastX=x; return 0;
            }
            if (!m_dragging) return 0;
            const float dx=((float)x-(float)m_lastX)/(float)width;
            m_lastX=x;
            // Ignore cursor warps rather than spinning after focus/resolution changes.
            if (dx < -0.12f || dx > 0.12f) return 0;
            return dx*6.283185307f;
        }
    };
}

#endif
