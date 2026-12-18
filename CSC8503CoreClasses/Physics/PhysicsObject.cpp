#include "PhysicsObject.h"
#include "PhysicsSystem.h"

using namespace NCL;
using namespace CSC8503;

PhysicsObject::PhysicsObject(Transform& parentTransform, const CollisionVolume* parentVolume)
	: transform(parentTransform)
{
	volume		= parentVolume;

	inverseMass = 1.0f;
	elasticity	= 0.8f;
	friction	= 0.8f;

	awake = true;
	sleepTimer = sleepTime;
	lastTransform = transform;
}

PhysicsObject::~PhysicsObject()	{

}

void PhysicsObject::ApplyAngularImpulse(const Vector3& force) {
	angularVelocity += inverseInteriaTensor * force;
}

void PhysicsObject::ApplyLinearImpulse(const Vector3& force) {
	linearVelocity += force * inverseMass;
}

void PhysicsObject::AddForce(const Vector3& addedForce) {
	Wake();
	force += addedForce;
}

void PhysicsObject::AddForceAtPosition(const Vector3& addedForce, const Vector3& position) {
	Wake();
	Vector3 localPos = position - transform.GetPosition();

	force  += addedForce;
	torque += Vector::Cross(localPos, addedForce);
}

void PhysicsObject::AddTorque(const Vector3& addedTorque) {
	Wake();
	torque += addedTorque;
}

void PhysicsObject::ClearForces() {
	force				= Vector3();
	torque				= Vector3();
}

void PhysicsObject::InitCubeInertia() {
	Vector3 dimensions	= transform.GetScale();

	Vector3 fullWidth = dimensions * 2.0f;

	Vector3 dimsSqr		= fullWidth * fullWidth;

	inverseInertia.x = (12.0f * inverseMass) / (dimsSqr.y + dimsSqr.z);
	inverseInertia.y = (12.0f * inverseMass) / (dimsSqr.x + dimsSqr.z);
	inverseInertia.z = (12.0f * inverseMass) / (dimsSqr.x + dimsSqr.y);
}

void PhysicsObject::InitSphereInertia() {
	float radius	= Vector::GetMaxElement(transform.GetScale());
	float i			= 2.5f * inverseMass / (radius*radius);

	inverseInertia	= Vector3(i, i, i);
}

void PhysicsObject::UpdateInertiaTensor() {
	Quaternion q = transform.GetOrientation();
	
	Matrix4 invOrientation	= Quaternion::RotationMatrix<Matrix4>(q.Conjugate());
	Matrix4 orientation		= Quaternion::RotationMatrix<Matrix4>(q);

	inverseInteriaTensor = orientation * Matrix::Scale(inverseInertia) *invOrientation;
}

void PhysicsObject::UpdateSleep(float dt)
{
	float posSqrDiff = Vector::LengthSquared(transform.GetPosition() - lastTransform.GetPosition());
	float rotDiff = Quaternion::RotDiffSq(transform.GetOrientation(), lastTransform.GetOrientation());

	if (!awake)
	{
		if (posSqrDiff < sleepPosSqTreshold || rotDiff < sleepRotSqTreshold)
		{
			Wake();
		}
		return;
	}

	bool sameTransform = posSqrDiff < sleepPosSqTreshold && rotDiff < sleepRotSqTreshold;
	sleepTimer = sameTransform ? sleepTimer - dt : sleepTime;

	if (sleepTimer <= 0.0f)
	{
		awake = false;

		linearVelocity = Vector3();
		angularVelocity = Vector3();
		ClearForces();
	}

	lastTransform = transform;
}

void PhysicsObject::Wake()
{
	if (awake) return;

	awake = true;
	sleepTimer = sleepTime;
	lastTransform = transform;
}