#include "PositionConstraint.h"
//#include "../../Common/Vector3.h"
#include "GameObject.h"
#include "PhysicsObject.h"
//#include "Debug.h"



using namespace NCL;
using namespace Maths;
using namespace CSC8503;

PositionConstraint::PositionConstraint(GameObject* a, GameObject* b, float d)
{
	objectA		= a;
	objectB		= b;
	distance	= d;
}

PositionConstraint::~PositionConstraint()
{

}

//a simple constraint that stops objects from being more than <distance> away
//from each other...this would be all we need to simulate a rope, or a ragdoll
void PositionConstraint::UpdateConstraint(float dt)	{
	Vector3 relativePos = objectA->GetTransform().GetPosition() - objectB->GetTransform().GetPosition();

	float currentDistance = Vector::Length(relativePos);

	float offset = distance - currentDistance;

	if (abs(offset) > 0.0f)
	{
		Vector3 offsetDir = Vector::Normalise(relativePos);

		PhysicsObject* physA = objectA->GetPhysicsObject();
		PhysicsObject* physB = objectB->GetPhysicsObject();
		
		bool awakeA = physA->GetAwake();
		bool awakeB = physB->GetAwake();

		if (!awakeA && !awakeB) return;

		float inverseMassA = physA->GetInverseMass();
		float inverseMassB = physB->GetInverseMass();

		if (!awakeA && inverseMassA > 0.0f) physA->Wake();
		if (!awakeB && inverseMassB > 0.0f) physB->Wake();//Wake non-static objects

		Vector3 relativeVelocity = physA->GetLinearVelocity() - physB->GetLinearVelocity();

		float constraintMass = inverseMassA + inverseMassB;

		if (constraintMass > 0.0f)
		{
			//how much of their relative force is affecting the constraint
			float velocityDot = Vector::Dot(relativeVelocity, offsetDir);
			float biasFactor = 0.01f;
			float bias = -(biasFactor / dt) * offset;

			float lambda = -(velocityDot + bias) / constraintMass;

			Vector3 aImpulse = offsetDir * lambda;
			Vector3 bImpulse = -offsetDir * lambda;

			physA->ApplyLinearImpulse(aImpulse);
			physB->ApplyLinearImpulse(bImpulse);

		}
	}
}
