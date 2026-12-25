#pragma once
#include <DirectXMath.h>
#include "Projections.h"
using namespace DirectX;

#include <algorithm>
#include <cmath>
struct WorldVector {
    using V=WorldVector;
    double x=0,y=0,z=0;
    V operator+(V v) const {return {x+v.x,y+v.y,z+v.z};}
    V operator-(V v) const {return {x-v.x,y-v.y,z-v.z};}
    V operator*(double s) const {return {x*s,y*s,z*s};}
    double dot(V v) const {return x*v.x+y*v.y+z*v.z;}
    V cross(V v) const {return {y*v.z-z*v.y,z*v.x-x*v.z,x*v.y-y*v.x};}
    double norm() const {return std::sqrt(dot(*this));}
    V unit() const {return *this*(1/std::max(norm(),1.e-30));}
    V turn(V axis,double angle) const {
        return *this*std::cos(angle)+axis.cross(*this)*std::sin(angle)+axis*(axis.dot(*this)*(1-std::cos(angle)));
    }
};

class Camera
{
public:
	Camera();
    // Double precision for the origin, even when the rendering backend uses
    // camera-relative coordinates. A Frame is an immutable rendering snapshot.
    struct Frame { WorldVector eye,right,up,forward; };
    Frame Snapshot(WorldVector eye) const;
    void Orient(WorldVector right, WorldVector up, WorldVector forward);
    void RotatePixels(float dx,float dy);
    void PanPixels(float dx,float dy,float gain=.25f);
	void SetProjectionValues(float viewWidth, float viewHeight, float nearZ, float farZ);

	const XMMATRIX& GetViewMatrix()	const;
	const XMMATRIX& GetProjectionMatrix() const;

	const XMMATRIX GetInverseMatrix() const;

	const XMVECTOR& GetPositionVector() const;
	const XMFLOAT3& GetPositionFloat3() const;

	const XMMATRIX& GetRotMatrix() const;
	const float GetScale() const;

	void SetScale(const float& scaleFactor);
	void AdjustScale(const float& scaleFactor, XMFLOAT2 scaleCenter);

	void SetPosition(const XMFLOAT3& pos);
	void AdjustPosition(const XMFLOAT3& pos);
	void AdjustPosition(const XMVECTOR& pos);

	void SetRotation(const XMMATRIX& rotMatrix);
	void AdjustRotation(const XMMATRIX& rotMatrix);

	const XMVECTOR& GetForwardVector();
	const XMVECTOR& GetRightVector();
	const XMVECTOR& GetBackwardVector();
	const XMVECTOR& GetLeftVector();
	const XMVECTOR& GetUpwardVector();
private:
	void UpdateViewMatrix();
	float DynamicHalfDepth() const;

	XMVECTOR posVector;
	XMFLOAT3 pos;
	XMMATRIX rotMatrix = XMMatrixIdentity();

	XMMATRIX viewMatrix;
	XMMATRIX projectionMatrix;

	double scale = 1.0;
	float baseViewWidth=1;
	float baseViewHeight=1;

	const XMVECTOR DEFAULT_FORWARD_VECTOR = XMVectorSet(0.0f, -1.0f, 0.0f, 0.0f);
	const XMVECTOR DEFAULT_UP_VECTOR = XMVectorSet(0.0f, 0.0f, 1.0, 0.0f);
	const XMVECTOR DEFAULT_BACKWARD_VECTOR = XMVectorSet(0.0f, 1.0f, 0.0f, 0.0f);
	const XMVECTOR DEFAULT_LEFT_VECTOR = XMVectorSet(1.0f, 0.0f, 0.0f, 0.0f);
	const XMVECTOR DEFAULT_RIGHT_VECTOR = XMVectorSet(-1.0f, 0.0f, 0.0f, 0.0f);

	XMVECTOR vec_forward;
	XMVECTOR vec_left;
	XMVECTOR vec_right;
	XMVECTOR vec_backward;
	XMVECTOR vec_upward;
};