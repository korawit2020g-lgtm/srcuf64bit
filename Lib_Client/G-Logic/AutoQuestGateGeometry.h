#ifndef AUTOQUEST_GATE_GEOMETRY_H
#define AUTOQUEST_GATE_GEOMETRY_H

#include <vector>

/* Clip a walkable triangle to the actual 3D gate volume. The caller provides
   D3DXVECTOR3; no render resources or changes to the gate trigger are required. */
namespace AUTOQUESTGATE
{
	inline float Component( const D3DXVECTOR3& point, int axis )
	{
		return axis == 0 ? point.x : axis == 1 ? point.y : point.z;
	}
	inline void Clip( std::vector<D3DXVECTOR3>& polygon, int axis, float bound, bool minimum )
	{
		if ( polygon.empty() ) return;
		std::vector<D3DXVECTOR3> result;
		D3DXVECTOR3 previous = polygon.back();
		float previousDistance = Component(previous,axis)-bound;
		bool previousInside = minimum ? previousDistance >= 0.0f : previousDistance <= 0.0f;
		for ( size_t i = 0; i < polygon.size(); ++i )
		{
			const D3DXVECTOR3 current = polygon[i];
			const float currentDistance = Component(current,axis)-bound;
			const bool currentInside = minimum ? currentDistance >= 0.0f : currentDistance <= 0.0f;
			if ( previousInside != currentInside )
			{
				const float t = previousDistance/(previousDistance-currentDistance);
				result.push_back(previous+(current-previous)*t);
			}
			if ( currentInside ) result.push_back(current);
			previous = current; previousDistance = currentDistance; previousInside = currentInside;
		}
		polygon.swap(result);
	}
	inline bool Intersect( const D3DXVECTOR3& a, const D3DXVECTOR3& b, const D3DXVECTOR3& c,
		const D3DXVECTOR3& minimum, const D3DXVECTOR3& maximum, D3DXVECTOR3& point )
	{
		/* Reject distant cells before allocating/clipping the polygon. */
		for ( int axis = 0; axis < 3; ++axis )
		{
			const float lo = Component(minimum,axis), hi = Component(maximum,axis);
			const float av = Component(a,axis), bv = Component(b,axis), cv = Component(c,axis);
			if ( lo > hi || (av < lo && bv < lo && cv < lo) || (av > hi && bv > hi && cv > hi) ) return false;
		}
		std::vector<D3DXVECTOR3> polygon;
		polygon.push_back(a); polygon.push_back(b); polygon.push_back(c);
		for ( int axis = 0; axis < 3; ++axis )
		{
			if ( Component(minimum,axis) > Component(maximum,axis) ) return false;
			Clip(polygon,axis,Component(minimum,axis),true);
			Clip(polygon,axis,Component(maximum,axis),false);
			if ( polygon.empty() ) return false;
		}
		point = D3DXVECTOR3(0,0,0);
		for ( size_t i = 0; i < polygon.size(); ++i ) point += polygon[i];
		point *= 1.0f/(float)polygon.size();
		return true;
	}
}

#endif
