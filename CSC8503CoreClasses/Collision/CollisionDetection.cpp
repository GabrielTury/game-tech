#include "CollisionDetection.h"
#include "CollisionVolume.h"
#include "AABBVolume.h"
#include "OBBVolume.h"
#include "SphereVolume.h"
#include "Window.h"
#include "Maths.h"
#include "Debug.h"

using namespace NCL;

bool CollisionDetection::RayPlaneIntersection(const Ray&r, const Plane&p, RayCollision& collisions) {
	float ln = Vector::Dot(p.GetNormal(), r.GetDirection());

	if (ln == 0.0f) {
		return false; //direction vectors are perpendicular!
	}
	
	Vector3 planePoint = p.GetPointOnPlane();

	Vector3 pointDir = planePoint - r.GetPosition();

	float d = Vector::Dot(pointDir, p.GetNormal()) / ln;

	collisions.collidedAt = r.GetPosition() + (r.GetDirection() * d);

	return true;
}

bool CollisionDetection::RayCompoundIntersection(const Ray& r, const Transform& worldTransform, const CompoundVolume& volume, RayCollision& collision)
{
	bool hit = false;

	for (const CompoundVolume::Child& child : volume.GetChildren()) {
		Transform childWorld =
			volume.GetChildWorldTransform(worldTransform, child);

		RayCollision childCollision;

		if (RayVolumeIntersection(r, childWorld, *child.volume, childCollision)) {
			if (!hit || childCollision.rayDistance < collision.rayDistance) {
				collision = childCollision;
				hit = true;
			}
		}
	}

	return hit;
}

bool CollisionDetection::RayIntersection(const Ray& r,GameObject& object, RayCollision& collision) {

	const Transform& worldTransform = object.GetTransform();
	const CollisionVolume* volume	= object.GetBoundingVolume();

	if (!volume) {
		return false;
	}

	return RayVolumeIntersection(r, worldTransform, *volume, collision);
}

bool CollisionDetection::RayVolumeIntersection(const Ray& r, const Transform& worldTransform, const CollisionVolume& volume, RayCollision& collision)
{
	bool hasCollided = false;

	switch (volume.type) {
	case VolumeType::AABB:		hasCollided = RayAABBIntersection(r, worldTransform, (const AABBVolume&)volume, collision); break;
	case VolumeType::OBB:		hasCollided = RayOBBIntersection(r, worldTransform, (const OBBVolume&)volume, collision); break;
	case VolumeType::Sphere:	hasCollided = RaySphereIntersection(r, worldTransform, (const SphereVolume&)volume, collision); break;
	case VolumeType::Compound:	hasCollided = RayCompoundIntersection(r, worldTransform, (const CompoundVolume&)volume, collision); break;
	case VolumeType::Capsule:	hasCollided = RayCapsuleIntersection(r, worldTransform, (const CapsuleVolume&)volume, collision); break;
	}

	return hasCollided;
}

bool CollisionDetection::RayBoxIntersection(const Ray&r, const Vector3& boxPos, const Vector3& boxSize, RayCollision& collision) {
	Vector3 boxMin = boxPos - boxSize;
	Vector3 boxMax = boxPos + boxSize;

	Vector3 rayPos = r.GetPosition();
	Vector3 rayDir = r.GetDirection();

	Vector3 tVals(-1, -1, -1);

	for (int i = 0; i < 3; ++i)
	{
		if (rayDir[i] > 0)
		{
			tVals[i] = (boxMin[i] - rayPos[i]) / rayDir[i];
		}
		else if (rayDir[i] < 0)
		{
			tVals[i] = (boxMax[i] - rayPos[i]) / rayDir[i];
		}
	}

	float bestT = Vector::GetMaxElement(tVals);

	if (bestT < 0.0f) return false;

	Vector3 intersection = rayPos + (rayDir * bestT);
	const float epsilon = 0.0001f;
	for (int i = 0; i < 3; ++i)
	{
		if (intersection[i] + epsilon < boxMin[i] || intersection[i] - epsilon > boxMax[i]) return false;
	}

	collision.collidedAt = intersection;
	collision.rayDistance = bestT;

	return true;
}

bool CollisionDetection::RayAABBIntersection(const Ray&r, const Transform& worldTransform, const AABBVolume& volume, RayCollision& collision) {
	Vector3 boxPos = worldTransform.GetPosition();
	Vector3 boxSize = volume.GetHalfDimensions();
	return RayBoxIntersection(r, boxPos, boxSize, collision);
}

bool CollisionDetection::RayOBBIntersection(const Ray&r, const Transform& worldTransform, const OBBVolume& volume, RayCollision& collision) {
	Quaternion orientation = worldTransform.GetOrientation();
	Vector3 position = worldTransform.GetPosition();

	Matrix3 transform = Quaternion::RotationMatrix<Matrix3>(orientation);
	Matrix3 invTransform = Quaternion::RotationMatrix<Matrix3>(orientation.Conjugate());

	Vector3 localRayPos = r.GetPosition() - position;

	Ray tempRay(invTransform * localRayPos, invTransform * r.GetDirection());

	bool collided = RayBoxIntersection(tempRay, Vector3(), volume.GetHalfDimensions(), collision);

	if (collided)
	{
		collision.collidedAt = transform * collision.collidedAt + position;
	}
	return collided;
}

bool CollisionDetection::RaySphereIntersection(const Ray&r, const Transform& worldTransform, const SphereVolume& volume, RayCollision& collision) {
	Vector3 spherePos = worldTransform.GetPosition();
	float sphereRadius = volume.GetRadius();

	Vector3 dir = (spherePos - r.GetPosition());
	
	float sphereProj = Vector::Dot(dir, r.GetDirection());

	if (sphereProj < 0.0f) return false; //negative dot means they are pointing in "oposite" direction

	Vector3 point = r.GetPosition() + (r.GetDirection() * sphereProj);

	float sphereDist = Vector::Length(point - spherePos);

	if (sphereDist > sphereRadius) return false;

	float offset = sqrt((sphereRadius * sphereRadius) - (sphereDist * sphereDist));
	
	collision.rayDistance = sphereProj - (offset);
	collision.collidedAt = r.GetPosition() + (r.GetDirection() * collision.rayDistance);

	return true;
}

bool CollisionDetection::RayCapsuleIntersection(const Ray& r, const Transform& worldTransform, const CapsuleVolume& volume, RayCollision& collision) {
	return false;
}

bool CollisionDetection::ObjectIntersection(GameObject* a, GameObject* b, CollisionInfo& collisionInfo) {
	const CollisionVolume* volA = a->GetBoundingVolume();
	const CollisionVolume* volB = b->GetBoundingVolume();

	if (!volA || !volB) {
		return false;
	}

	collisionInfo.a = a;
	collisionInfo.b = b;

	const Transform& transformA = a->GetConstTransform();
	const Transform& transformB = b->GetConstTransform();

	return VolumeIntersection(*volA, transformA, *volB, transformB, collisionInfo);
}

bool CollisionDetection::VolumeIntersection(const CollisionVolume& volumeA, const Transform& worldTransformA, const CollisionVolume& volumeB, const Transform& worldTransformB, CollisionInfo& collisionInfo)
{
	GameObject* a = collisionInfo.a;
	GameObject* b = collisionInfo.b;

	VolumeType pairType = (VolumeType)((int)volumeA.type | (int)volumeB.type);

	//Two AABBs
	if (pairType == VolumeType::AABB) {
		return AABBIntersection((AABBVolume&)volumeA, worldTransformA, (AABBVolume&)volumeB, worldTransformB, collisionInfo);
	}
	//Two Spheres
	if (pairType == VolumeType::Sphere) {
		return SphereIntersection((SphereVolume&)volumeA, worldTransformA, (SphereVolume&)volumeB, worldTransformB, collisionInfo);
	}
	//Two OBBs
	if (pairType == VolumeType::OBB) {
		return OBBIntersection((OBBVolume&)volumeA, worldTransformA, (OBBVolume&)volumeB, worldTransformB, collisionInfo);
	}

	if (pairType == VolumeType::Compound)
	{
		return CompoundIntersection((CompoundVolume&)volumeA, worldTransformA, (CompoundVolume&)volumeB, worldTransformB, collisionInfo);
	}
	//Two Capsules

	//AABB vs Sphere pairs
	if (volumeA.type == VolumeType::AABB && volumeB.type == VolumeType::Sphere) {
		return AABBSphereIntersection((AABBVolume&)volumeA, worldTransformA, (SphereVolume&)volumeB, worldTransformB, collisionInfo);
	}
	if (volumeA.type == VolumeType::Sphere && volumeB.type == VolumeType::AABB) {
		collisionInfo.a = b;
		collisionInfo.b = a;
		return AABBSphereIntersection((AABBVolume&)volumeB, worldTransformB, (SphereVolume&)volumeA, worldTransformA, collisionInfo);
	}

	//OBB vs sphere pairs
	if (volumeA.type == VolumeType::OBB && volumeB.type == VolumeType::Sphere) {
		return OBBSphereIntersection((OBBVolume&)volumeA, worldTransformA, (SphereVolume&)volumeB, worldTransformB, collisionInfo);
	}
	if (volumeA.type == VolumeType::Sphere && volumeB.type == VolumeType::OBB) {
		collisionInfo.a = b;
		collisionInfo.b = a;
		return OBBSphereIntersection((OBBVolume&)volumeB, worldTransformB, (SphereVolume&)volumeA, worldTransformA, collisionInfo);
	}

	//Capsule vs other interactions
	if (volumeA.type == VolumeType::Capsule && volumeB.type == VolumeType::Sphere) {
		return SphereCapsuleIntersection((CapsuleVolume&)volumeA, worldTransformA, (SphereVolume&)volumeB, worldTransformB, collisionInfo);
	}
	if (volumeA.type == VolumeType::Sphere && volumeB.type == VolumeType::Capsule) {
		collisionInfo.a = b;
		collisionInfo.b = a;
		return SphereCapsuleIntersection((CapsuleVolume&)volumeB, worldTransformB, (SphereVolume&)volumeA, worldTransformA, collisionInfo);
	}

	if (volumeA.type == VolumeType::Capsule && volumeB.type == VolumeType::AABB) {
		return AABBCapsuleIntersection((CapsuleVolume&)volumeA, worldTransformA, (AABBVolume&)volumeB, worldTransformB, collisionInfo);
	}
	if (volumeA.type == VolumeType::AABB && volumeB.type == VolumeType::Capsule) {
		collisionInfo.a = b;
		collisionInfo.b = a;
		return AABBCapsuleIntersection((CapsuleVolume&)volumeB, worldTransformB, (AABBVolume&)volumeA, worldTransformA, collisionInfo);
	}

	if (volumeA.type == VolumeType::OBB && volumeB.type == VolumeType::AABB)
	{
		return OBBAABBIntersction((OBBVolume&)volumeA, worldTransformA, (AABBVolume&)volumeB, worldTransformB, collisionInfo);
	}
	if (volumeA.type == VolumeType::AABB && volumeB.type == VolumeType::OBB)
	{
		collisionInfo.a = b;
		collisionInfo.b = a;
		return OBBAABBIntersction((OBBVolume&)volumeB, worldTransformB, (AABBVolume&)volumeA, worldTransformA, collisionInfo);
	}
	//AABB x Compound
	if (volumeA.type == VolumeType::Compound && volumeB.type == VolumeType::AABB)
	{
		return CompoundIntersection((CompoundVolume&)volumeA, worldTransformA, (AABBVolume&)volumeB, worldTransformB, collisionInfo);
	}
	if (volumeA.type == VolumeType::AABB && volumeB.type == VolumeType::Compound)
	{
		collisionInfo.a = b;
		collisionInfo.b = a;
		return CompoundIntersection((CompoundVolume&)volumeA, worldTransformA, (AABBVolume&)volumeB, worldTransformB, collisionInfo);
	}
	//OBB x Ccompound
	if (volumeA.type == VolumeType::Compound && volumeB.type == VolumeType::OBB)
	{
		return CompoundIntersection((CompoundVolume&)volumeA, worldTransformA, (OBBVolume&)volumeB, worldTransformB, collisionInfo);
	}
	if (volumeA.type == VolumeType::OBB && volumeB.type == VolumeType::Compound)
	{
		collisionInfo.a = b;
		collisionInfo.b = a;
		return CompoundIntersection((CompoundVolume&)volumeA, worldTransformA, (OBBVolume&)volumeB, worldTransformB, collisionInfo);
	}
	//Sphere x Compound
	if (volumeA.type == VolumeType::Compound && volumeB.type == VolumeType::Sphere)
	{
		return CompoundIntersection((CompoundVolume&)volumeA, worldTransformA, (SphereVolume&)volumeB, worldTransformB, collisionInfo);
	}
	if (volumeA.type == VolumeType::Sphere && volumeB.type == VolumeType::Compound)
	{
		collisionInfo.a = b;
		collisionInfo.b = a;
		return CompoundIntersection((CompoundVolume&)volumeA, worldTransformA, (SphereVolume&)volumeB, worldTransformB, collisionInfo);
	}
	
	return false;
}

bool CollisionDetection::AABBTest(const Vector3& posA, const Vector3& posB, const Vector3& halfSizeA, const Vector3& halfSizeB) {
	Vector3 delta = posB - posA;
	Vector3 totalSize = halfSizeA + halfSizeB;

	if (abs(delta.x) < totalSize.x &&
		abs(delta.y) < totalSize.y &&
		abs(delta.z) < totalSize.z) {
		return true;
	}
	return false;
}

//AABB/AABB Collisions
bool CollisionDetection::AABBIntersection(const AABBVolume& volumeA, const Transform& worldTransformA,
	const AABBVolume& volumeB, const Transform& worldTransformB, CollisionInfo& collisionInfo) {
	Vector3 boxAPos = worldTransformA.GetPosition();
	Vector3 boxBPos = worldTransformB.GetPosition();

	Vector3 boxASize = volumeA.GetHalfDimensions();
	Vector3 boxBSize = volumeB.GetHalfDimensions();

	bool overlap = AABBTest(boxAPos, boxBPos, boxASize, boxBSize);

	if (overlap)
	{
		static const Vector3 faces[6] =
		{
			Vector3(-1, 0, 0), Vector3(1, 0, 0),
			Vector3(0, -1, 0), Vector3(0, 1, 0),
			Vector3(0, 0, -1), Vector3(0, 0, 1)
		};

		Vector3 maxA = boxAPos + boxASize;
		Vector3 minA = boxAPos - boxASize;

		Vector3 maxB = boxBPos + boxBSize;
		Vector3 minB = boxBPos - boxBSize;

		float distances[6] =
		{
			maxB.x - minA.x,
			maxA.x - minB.x,
			maxB.y - minA.y,
			maxA.y - minB.y,
			maxB.z - minA.z,
			maxA.z - minB.z,
		};
		float penetration = FLT_MAX;
		Vector3 bestAxis;

		for (int i = 0; i < 6; i++)
		{
			if (distances[i] < penetration)
			{
				penetration = distances[i];
				bestAxis = faces[i];
			}
		}

		collisionInfo.AddContactPoint(Vector3(), Vector3(), bestAxis, penetration);
		return true;
	}
	return false;
}

//Sphere / Sphere Collision
bool CollisionDetection::SphereIntersection(const SphereVolume& volumeA, const Transform& worldTransformA,
	const SphereVolume& volumeB, const Transform& worldTransformB, CollisionInfo& collisionInfo) {
	
	float radii = volumeA.GetRadius() + volumeB.GetRadius();
	Vector3 delta = worldTransformB.GetPosition() - worldTransformA.GetPosition();

	float deltaLength = Vector::Length(delta);

	if (deltaLength < radii) {
		float penetration = radii - deltaLength;
		Vector3 normal = Vector::Normalise(delta);
		Vector3 localA = normal * volumeA.GetRadius();
		Vector3 localB = -normal * volumeB.GetRadius();

		collisionInfo.AddContactPoint(localA, localB, normal, penetration);
		return true;
	}

	return false;
}

//AABB - Sphere Collision
bool CollisionDetection::AABBSphereIntersection(const AABBVolume& volumeA, const Transform& worldTransformA,
	const SphereVolume& volumeB, const Transform& worldTransformB, CollisionInfo& collisionInfo) {
	
	Vector3 boxSize = volumeA.GetHalfDimensions();

	Vector3 delta = worldTransformB.GetPosition() - worldTransformA.GetPosition();

	Vector3 closestPointOnBox = Vector::Clamp(delta, -boxSize, boxSize);

	Vector3 localPoint = delta - closestPointOnBox;
	float distance = Vector::Length(localPoint);

	if (distance < volumeB.GetRadius()) {
		Vector3 collisionNormal = Vector::Normalise(localPoint);
		float penetration = volumeB.GetRadius() - distance;

		Vector3 localA = Vector3();
		Vector3 localB = -collisionNormal * volumeB.GetRadius();

		collisionInfo.AddContactPoint(localA, localB, collisionNormal, penetration);
		return true;
	}
	return false;
}

bool  CollisionDetection::OBBSphereIntersection(const OBBVolume& volumeA, const Transform& worldTransformA,
	const SphereVolume& volumeB, const Transform& worldTransformB, CollisionInfo& collisionInfo) {
	Vector3 centreA = worldTransformA.GetPosition();
	Vector3 sphereCentre = worldTransformB.GetPosition();

	Vector3 halfA = volumeA.GetHalfDimensions();

	Matrix3 rotationA = Quaternion::RotationMatrix<Matrix3>(worldTransformA.GetOrientation());

	Vector3 axes[3] = { rotationA * Vector3(1, 0, 0), rotationA * Vector3(0, 1, 0), rotationA * Vector3(0, 0, 1) };//Stores local axis for the object

	Vector3 delta = sphereCentre - centreA; //Vector from A->B

	Vector3 closestPoint = centreA;

	for (int dimension = 0; dimension < 3; dimension++)
	{
		Vector3 axis = axes[dimension];
		float axisDist = Vector::Dot(delta, axis);

		float halfDimension = halfA[dimension];
		axisDist = (axisDist >= halfDimension) ? halfDimension : (axisDist <= -halfDimension) ? -halfDimension : axisDist;
		
		closestPoint += axis * axisDist;
	}

	Vector3 localPoint = sphereCentre - closestPoint;
	float distance = Vector::Length(localPoint);
	
	if (distance < volumeB.GetRadius()) {
		Vector3 collisionNormal = Vector::Normalise(localPoint);
		float penetration = volumeB.GetRadius() - distance;

		Vector3 localA = closestPoint - centreA;
		Vector3 localB = -collisionNormal * volumeB.GetRadius();

		collisionInfo.AddContactPoint(localA, localB, collisionNormal, penetration);
		return true;
	}
	return false;
}

bool CollisionDetection::AABBCapsuleIntersection(
	const CapsuleVolume& volumeA, const Transform& worldTransformA,
	const AABBVolume& volumeB, const Transform& worldTransformB, CollisionInfo& collisionInfo) {
	return false;
}

bool CollisionDetection::SphereCapsuleIntersection(
	const CapsuleVolume& volumeA, const Transform& worldTransformA,
	const SphereVolume& volumeB, const Transform& worldTransformB, CollisionInfo& collisionInfo) {
	return false;
}

bool CollisionDetection::OBBIntersection(const OBBVolume& volumeA, const Transform& worldTransformA,
	const OBBVolume& volumeB, const Transform& worldTransformB, CollisionInfo& collisionInfo) 
{

	Vector3 centreA = worldTransformA.GetPosition();
	Vector3 centreB = worldTransformB.GetPosition();

	Vector3 halfA = volumeA.GetHalfDimensions();
	Vector3 halfB = volumeB.GetHalfDimensions();

	Matrix3 rotationA = Quaternion::RotationMatrix<Matrix3>(worldTransformA.GetOrientation());
	Matrix3 rotationB = Quaternion::RotationMatrix<Matrix3>(worldTransformB.GetOrientation());

	Vector3 axesA[3] = { rotationA * Vector3(1, 0, 0), rotationA * Vector3(0, 1, 0), rotationA * Vector3(0, 0, 1) };//Stores local axis for the object
	Vector3 axesB[3] = { rotationB * Vector3(1, 0, 0), rotationB * Vector3(0, 1, 0), rotationB * Vector3(0, 0, 1) };//Stores local axis for the object

	Vector3 delta = centreB - centreA; //Vector from A->B

	float	bestScore = FLT_MAX;
	float	penetration = 0.0f;
	int		bestIndex = -1;
	Vector3 normal;

	for (int index = 0; index < 15; ++index) {
		Vector3 axis;
		if (index < 3) {
			axis = axesA[index]; //volume A normals axis
		}
		else if (index < 6) {
			axis = axesB[index - 3]; //volume B normals axis
		}
		else {
			axis = Vector::Cross(axesA[(index - 6) / 3], axesB[(index - 6) % 3]); //AB edges
		}

		float length = Vector::Length(axis);
		if (length < 0.001f) {
			continue; // the two edges are parallel, so there is no new direction to test
		}
		axis = Vector::Normalise(axis);

		//How far each projection goes in each axis
		float radiusA = 0.0f;
		float radiusB = 0.0f;
		for (int i = 0; i < 3; ++i) {
			radiusA += fabsf(Vector::Dot(axesA[i], axis)) * halfA[i]; //fabs = float absolute
			radiusB += fabsf(Vector::Dot(axesB[i], axis)) * halfB[i];
		}

		float distance = Vector::Dot(delta, axis);//Dot produtct projects the Vector between the two centres to the corresponding axis, getting how distant they are in that axis
		float overlap = radiusA + radiusB - fabsf(distance);

		if (overlap <= 0.0f) {
			return false; //means 1 axis is not overlapping, therefore there is no collision
		}

		// Slightly prefer face axes, so resting boxes don't flicker between contact types //@AI suggestion
		float score = index < 6 ? overlap : overlap * 1.05f + 0.001f;

		if (score < bestScore) {
			bestScore = score;
			penetration = overlap;
			bestIndex = index;
			normal = distance < 0.0f ? -axis : axis; // always points A -> B
		}
	}

	// ---------- 3. Find the contact point ----------
	Vector3 onA;
	Vector3 onB;

	if (bestIndex < 6) { // a face is involved
		// The 'reference' box owns the face, the 'incident' box is pushing into it
		bool aIsReference = bestIndex < 3;
		int refAxis = bestIndex % 3;

		Vector3 refCentre = aIsReference ? centreA : centreB;
		Vector3 refHalf = aIsReference ? halfA : halfB;
		const Vector3* refAxes = aIsReference ? axesA : axesB;

		Vector3 incCentre = aIsReference ? centreB : centreA;
		Vector3 incHalf = aIsReference ? halfB : halfA;
		const Vector3* incAxes = aIsReference ? axesB : axesA;

		Vector3 refNormal = aIsReference ? normal : -normal; // out of ref, towards inc

		// 3a. Incident face: the face of 'inc' that most directly opposes refNormal
		int k = 0;
		for (int i = 1; i < 3; ++i) {
			if (fabsf(Vector::Dot(incAxes[i], refNormal)) > fabsf(Vector::Dot(incAxes[k], refNormal))) {
				k = i;
			}
		}
		float sign = Vector::Dot(incAxes[k], refNormal) > 0.0f ? -1.0f : 1.0f;

		int u = (k + 1) % 3;
		int v = (k + 2) % 3;
		Vector3 faceCentre = incCentre + incAxes[k] * (sign * incHalf[k]);
		Vector3 U = incAxes[u] * incHalf[u];
		Vector3 V = incAxes[v] * incHalf[v];

		std::vector<Vector3> polygon = {
			faceCentre + U + V, faceCentre - U + V,
			faceCentre - U - V, faceCentre + U - V
		};

		// 3b. Clip it against the 4 side planes of the reference face
		for (int plane = 0; plane < 4; ++plane) {
			int t = (refAxis + 1 + plane / 2) % 3;
			Vector3 side = plane % 2 == 0 ? refAxes[t] : -refAxes[t];
			float limit = Vector::Dot(side, refCentre) + refHalf[t];

			std::vector<Vector3> clipped;
			for (size_t i = 0; i < polygon.size(); ++i) {
				Vector3 start = polygon[i];
				Vector3 end = polygon[(i + 1) % polygon.size()];

				float startDist = Vector::Dot(side, start) - limit; // <= 0 means inside
				float endDist = Vector::Dot(side, end) - limit;

				if (startDist <= 0.0f) {
					clipped.push_back(start);
				}
				if ((startDist <= 0.0f) != (endDist <= 0.0f)) { // edge crosses the plane
					float s = startDist / (startDist - endDist);
					clipped.push_back(start + (end - start) * s);
				}
			}
			polygon = clipped;
		}

		// 3c. Average the points that are below the reference face
		float faceOffset = Vector::Dot(refNormal, refCentre) + refHalf[refAxis];

		Vector3 pointSum;
		float depthSum = 0.0f;
		int count = 0;

		for (const Vector3& p : polygon) {
			float depth = faceOffset - Vector::Dot(refNormal, p);
			if (depth >= 0.0f) {
				pointSum = pointSum + p;
				depthSum += depth;
				count++;
			}
		}

		Vector3 onRef;
		Vector3 onInc;
		if (count > 0) {
			onInc = pointSum * (1.0f / count);
			onRef = onInc + refNormal * (depthSum / count);
		}
		else { // rare numerical case: fall back to the deepest corner of 'inc'
			onInc = incCentre;
			for (int i = 0; i < 3; ++i) {
				float s = Vector::Dot(incAxes[i], refNormal) > 0.0f ? -1.0f : 1.0f;
				onInc = onInc + incAxes[i] * (s * incHalf[i]);
			}
			onRef = onInc + refNormal * penetration;
		}

		onA = aIsReference ? onRef : onInc;
		onB = aIsReference ? onInc : onRef;
	}
	else { // edge against edge
		int i = (bestIndex - 6) / 3; // edge direction on A
		int j = (bestIndex - 6) % 3; // edge direction on B

		// Midpoint of the edge on each box that is closest to the other box
		Vector3 pA = centreA;
		Vector3 pB = centreB;
		for (int k = 0; k < 3; ++k) {
			if (k != i) {
				float s = Vector::Dot(axesA[k], normal) > 0.0f ? 1.0f : -1.0f;
				pA = pA + axesA[k] * (s * halfA[k]);
			}
			if (k != j) {
				float s = Vector::Dot(axesB[k], normal) > 0.0f ? -1.0f : 1.0f;
				pB = pB + axesB[k] * (s * halfB[k]);
			}
		}

		// Closest points between the lines pA + s*dA and pB + t*dB
		Vector3 dA = axesA[i];
		Vector3 dB = axesB[j];
		Vector3 r = pA - pB;

		float e = Vector::Dot(dA, dB);
		float c = Vector::Dot(dA, r);
		float f = Vector::Dot(dB, r);

		float s = (e * f - c) / (1.0f - e * e); // parallel edges were skipped earlier
		float t = f + e * s;

		// Stay on the actual edges
		s = fmaxf(-halfA[i], fminf(s, halfA[i]));
		t = fmaxf(-halfB[j], fminf(t, halfB[j]));

		onA = pA + dA * s;
		onB = pB + dB * t;
	}

	// Offsets from each object's centre (world orientation), like SphereIntersection
	collisionInfo.AddContactPoint(onA - centreA, onB - centreB, normal, penetration);
	return true;
}

bool CollisionDetection::OBBAABBIntersction(const OBBVolume& volumeA, const Transform& worldTransformA, const AABBVolume& volumeB, const Transform& worldTransformB, CollisionInfo& collisionInfo)
{
	Vector3 obbPos = worldTransformA.GetPosition();
	Vector3 aabbPos = worldTransformB.GetPosition();

	Vector3 halfObb = volumeA.GetHalfDimensions();
	Vector3 halfAabb = volumeB.GetHalfDimensions();

	Matrix3 rotationObb = Quaternion::RotationMatrix<Matrix3>(worldTransformA.GetOrientation());	

	Vector3 obbAxes[3] = { rotationObb * Vector3(1, 0, 0), rotationObb * Vector3(0, 1, 0), rotationObb * Vector3(0, 0, 1) };//Stores local axis for the object
	Vector3 worldAxes[3] = {Vector3(1,0,0), Vector3(0,1,0), Vector3(0,0,1)};

	Vector3 delta = aabbPos - obbPos; //Vector from A->B

	float	bestScore = FLT_MAX;
	float	penetration = 0.0f;
	int		bestIndex = -1;
	Vector3 normal;

	for (int index = 0; index < 15; ++index) {
		Vector3 axis;
		if (index < 3) {
			axis = obbAxes[index]; //volume A normals axis
		}
		else if (index < 6) {
			axis = worldAxes[index - 3]; //volume B normals axis
		}
		else {
			axis = Vector::Cross(obbAxes[(index - 6) / 3], worldAxes[(index - 6) % 3]); //AB edges
		}

		float length = Vector::Length(axis);
		if (length < 0.001f) {
			continue; // the two edges are parallel, so there is no new direction to test
		}
		axis = Vector::Normalise(axis);

		//How far each projection goes in each axis
		float radiusA = 0.0f;
		float radiusB = 0.0f;
		for (int i = 0; i < 3; ++i) {
			radiusA += fabsf(Vector::Dot(obbAxes[i], axis)) * halfObb[i]; //fabs = float absolute
			radiusB += fabsf(Vector::Dot(worldAxes[i], axis)) * halfAabb[i];
		}

		float distance = Vector::Dot(delta, axis);//Dot produtct projects the Vector between the two centres to the corresponding axis, getting how distant they are in that axis
		float overlap = radiusA + radiusB - fabsf(distance);

		if (overlap <= 0.0f) {
			return false; //means 1 axis is not overlapping, therefore there is no collision
		}

		// Slightly prefer face axes, so resting boxes don't flicker between contact types //@AI suggestion
		float score = index < 6 ? overlap : overlap * 1.05f + 0.001f;//epislon

		if (score < bestScore) {
			bestScore = score;
			penetration = overlap;
			bestIndex = index;
			normal = distance < 0.0f ? -axis : axis; // always points A -> B
		}
	}

	// ---------- 3. Find the contact point ----------
	Vector3 onA;
	Vector3 onB;

	if (bestIndex < 6) { // a face is involved
		// The 'reference' box owns the face, the 'incident' box is pushing into it
		bool aIsReference = bestIndex < 3;
		int refAxis = bestIndex % 3;

		Vector3 refCentre = aIsReference ? obbPos : aabbPos;
		Vector3 refHalf = aIsReference ? halfObb : halfAabb;
		const Vector3* refAxes = aIsReference ? obbAxes : worldAxes;

		Vector3 incCentre = aIsReference ? aabbPos : obbPos;
		Vector3 incHalf = aIsReference ? halfAabb : halfObb;
		const Vector3* incAxes = aIsReference ? worldAxes : obbAxes;

		Vector3 refNormal = aIsReference ? normal : -normal; // out of ref, towards inc

		// 3a. Incident face: the face of 'inc' that most directly opposes refNormal
		int k = 0;
		for (int i = 1; i < 3; ++i) {
			if (fabsf(Vector::Dot(incAxes[i], refNormal)) > fabsf(Vector::Dot(incAxes[k], refNormal))) {
				k = i;
			}
		}
		float sign = Vector::Dot(incAxes[k], refNormal) > 0.0f ? -1.0f : 1.0f;

		int u = (k + 1) % 3;
		int v = (k + 2) % 3;
		Vector3 faceCentre = incCentre + incAxes[k] * (sign * incHalf[k]);
		Vector3 U = incAxes[u] * incHalf[u];
		Vector3 V = incAxes[v] * incHalf[v];

		std::vector<Vector3> polygon = {
			faceCentre + U + V, faceCentre - U + V,
			faceCentre - U - V, faceCentre + U - V
		};

		// 3b. Clip it against the 4 side planes of the reference face
		for (int plane = 0; plane < 4; ++plane) {
			int t = (refAxis + 1 + plane / 2) % 3;
			Vector3 side = plane % 2 == 0 ? refAxes[t] : -refAxes[t];
			float limit = Vector::Dot(side, refCentre) + refHalf[t];

			std::vector<Vector3> clipped;
			for (size_t i = 0; i < polygon.size(); ++i) {
				Vector3 start = polygon[i];
				Vector3 end = polygon[(i + 1) % polygon.size()];

				float startDist = Vector::Dot(side, start) - limit; // <= 0 means inside
				float endDist = Vector::Dot(side, end) - limit;

				if (startDist <= 0.0f) {
					clipped.push_back(start);
				}
				if ((startDist <= 0.0f) != (endDist <= 0.0f)) { // edge crosses the plane
					float s = startDist / (startDist - endDist);
					clipped.push_back(start + (end - start) * s);
				}
			}
			polygon = clipped;
		}

		// 3c. Average the points that are below the reference face
		float faceOffset = Vector::Dot(refNormal, refCentre) + refHalf[refAxis];

		Vector3 pointSum;
		float depthSum = 0.0f;
		int count = 0;

		for (const Vector3& p : polygon) {
			float depth = faceOffset - Vector::Dot(refNormal, p);
			if (depth >= 0.0f) {
				pointSum = pointSum + p;
				depthSum += depth;
				count++;
			}
		}

		Vector3 onRef;
		Vector3 onInc;
		if (count > 0) {
			onInc = pointSum * (1.0f / count);
			onRef = onInc + refNormal * (depthSum / count);
		}
		else { // rare numerical case: fall back to the deepest corner of 'inc'
			onInc = incCentre;
			for (int i = 0; i < 3; ++i) {
				float s = Vector::Dot(incAxes[i], refNormal) > 0.0f ? -1.0f : 1.0f;
				onInc = onInc + incAxes[i] * (s * incHalf[i]);
			}
			onRef = onInc + refNormal * penetration;
		}

		onA = aIsReference ? onRef : onInc;
		onB = aIsReference ? onInc : onRef;
	}
	else { // edge against edge
		int i = (bestIndex - 6) / 3; // edge direction on A
		int j = (bestIndex - 6) % 3; // edge direction on B

		// Midpoint of the edge on each box that is closest to the other box
		Vector3 pA = obbPos;
		Vector3 pB = aabbPos;
		for (int k = 0; k < 3; ++k) {
			if (k != i) {
				float s = Vector::Dot(obbAxes[k], normal) > 0.0f ? 1.0f : -1.0f;
				pA = pA + obbAxes[k] * (s * halfObb[k]);
			}
			if (k != j) {
				float s = Vector::Dot(worldAxes[k], normal) > 0.0f ? -1.0f : 1.0f;
				pB = pB + worldAxes[k] * (s * halfAabb[k]);
			}
		}

		// Closest points between the lines pA + s*dA and pB + t*dB
		Vector3 dA = obbAxes[i];
		Vector3 dB = worldAxes[j];
		Vector3 r = pA - pB;

		float e = Vector::Dot(dA, dB);
		float c = Vector::Dot(dA, r);
		float f = Vector::Dot(dB, r);

		float s = (e * f - c) / (1.0f - e * e); // parallel edges were skipped earlier
		float t = f + e * s;

		// Stay on the actual edges
		s = fmaxf(-halfObb[i], fminf(s, halfObb[i]));
		t = fmaxf(-halfAabb[j], fminf(t, halfAabb[j]));

		onA = pA + dA * s;
		onB = pB + dB * t;
	}

	// Offsets from each object's centre (world orientation), like SphereIntersection
	collisionInfo.AddContactPoint(onA - obbPos, onB - aabbPos, normal, penetration);
	return true;
}

bool CollisionDetection::CompoundIntersection(const CompoundVolume& volumeA, const Transform& worldTransformA,
	const CollisionVolume& volumeB, const Transform& worldTransformB, CollisionInfo& collisionInfo)
{
	bool found = false;
	float deepestPen = 0.0f;

	for (const CompoundVolume::Child& childA : volumeA.GetChildren()) {
		Transform childWorldA =
			volumeA.GetChildWorldTransform(worldTransformA, childA);

		Vector3 offsetA =
			childWorldA.GetPosition() - worldTransformA.GetPosition();

		if (volumeB.type == VolumeType::Compound) {
			const CompoundVolume& compoundB = (const CompoundVolume&)volumeB;

			for (const CompoundVolume::Child& childB : compoundB.GetChildren()) {
				Transform childWorldB =
					compoundB.GetChildWorldTransform(worldTransformB, childB);

				Vector3 offsetB =
					childWorldB.GetPosition() - worldTransformB.GetPosition();

				CollisionInfo childInfo;

				if (!VolumeIntersection(*childA.volume, childWorldA,
					*childB.volume, childWorldB,
					childInfo)) {
					continue;
				}

				float penetration = childInfo.point.penetration;

				if (!found || penetration > deepestPen) {
					found = true;
					deepestPen = penetration;

					collisionInfo.AddContactPoint(
						childInfo.point.localA + offsetA,
						childInfo.point.localB + offsetB,
						childInfo.point.normal,
						penetration);
				}
			}
		}
		else {
			CollisionInfo childInfo;

			if (!VolumeIntersection(*childA.volume, childWorldA,
				volumeB, worldTransformB,
				childInfo)) {
				continue;
			}

			float penetration = childInfo.point.penetration;

			if (!found || penetration > deepestPen) {
				found = true;
				deepestPen = penetration;

				collisionInfo.AddContactPoint(
					childInfo.point.localA + offsetA,
					childInfo.point.localB,
					childInfo.point.normal,
					penetration);
			}
		}
	}

	return found;
}

Matrix4 GenerateInverseView(const Camera &c) {
	float pitch = c.GetPitch();
	float yaw	= c.GetYaw();
	Vector3 position = c.GetPosition();

	Matrix4 iview =
		Matrix::Translation(position) *
		Matrix::Rotation(-yaw, Vector3(0, -1, 0)) *
		Matrix::Rotation(-pitch, Vector3(-1, 0, 0));

	return iview;
}

Matrix4 GenerateInverseProjection(float aspect, float nearPlane, float farPlane, float fov) {
	float negDepth = nearPlane - farPlane;

	float invNegDepth = negDepth / (2 * (farPlane * nearPlane));

	Matrix4 m;

	float h = 1.0f / tan(fov*PI_OVER_360);

	m.array[0][0] = aspect / h;
	m.array[1][1] = tan(fov * PI_OVER_360);
	m.array[2][2] = 0.0f;

	m.array[2][3] = invNegDepth;//// +PI_OVER_360;
	m.array[3][2] = -1.0f;
	m.array[3][3] = (0.5f / nearPlane) + (0.5f / farPlane);

	return m;
}

Vector3 CollisionDetection::Unproject(const Vector3& screenPos, const PerspectiveCamera& cam) {
	Vector2i screenSize = Window::GetWindow()->GetScreenSize();

	float aspect	= Window::GetWindow()->GetScreenAspect();
	float fov		= cam.GetFieldOfVision();
	float nearPlane = cam.GetNearPlane();
	float farPlane  = cam.GetFarPlane();

	//Create our inverted matrix! Note how that to get a correct inverse matrix,
	//the order of matrices used to form it are inverted, too.
	Matrix4 invVP = GenerateInverseView(cam) * GenerateInverseProjection(aspect, fov, nearPlane, farPlane);

	//Our mouse position x and y values are in 0 to screen dimensions range,
	//so we need to turn them into the -1 to 1 axis range of clip space.
	//We can do that by dividing the mouse values by the width and height of the
	//screen (giving us a range of 0.0 to 1.0), multiplying by 2 (0.0 to 2.0)
	//and then subtracting 1 (-1.0 to 1.0).
	Vector4 clipSpace = Vector4(
		(screenPos.x / (float)screenSize.x) * 2.0f - 1.0f,
		(screenPos.y / (float)screenSize.y) * 2.0f - 1.0f,
		(screenPos.z),
		1.0f
	);

	//Then, we multiply our clipspace coordinate by our inverted matrix
	Vector4 transformed = invVP * clipSpace;

	//our transformed w coordinate is now the 'inverse' perspective divide, so
	//we can reconstruct the final world space by dividing x,y,and z by w.
	return Vector3(transformed.x / transformed.w, transformed.y / transformed.w, transformed.z / transformed.w);
}

Ray CollisionDetection::BuildRayFromMouse(const PerspectiveCamera& cam) {
	Vector2 screenMouse = Window::GetMouse()->GetAbsolutePosition();
	Vector2i screenSize	= Window::GetWindow()->GetScreenSize();

	//We remove the y axis mouse position from height as OpenGL is 'upside down',
	//and thinks the bottom left is the origin, instead of the top left!
	Vector3 nearPos = Vector3(screenMouse.x,
		screenSize.y - screenMouse.y,
		-0.99999f
	);

	//We also don't use exactly 1.0 (the normalised 'end' of the far plane) as this
	//causes the unproject function to go a bit weird. 
	Vector3 farPos = Vector3(screenMouse.x,
		screenSize.y - screenMouse.y,
		0.99999f
	);

	Vector3 a = Unproject(nearPos, cam);
	Vector3 b = Unproject(farPos, cam);
	Vector3 c = b - a;

	c = Vector::Normalise(c);

	return Ray(cam.GetPosition(), c);
}

//http://bookofhook.com/mousepick.pdf
Matrix4 CollisionDetection::GenerateInverseProjection(float aspect, float fov, float nearPlane, float farPlane) {
	Matrix4 m;

	float t = tan(fov*PI_OVER_360);

	float neg_depth = nearPlane - farPlane;

	const float h = 1.0f / t;

	float c = (farPlane + nearPlane) / neg_depth;
	float e = -1.0f;
	float d = 2.0f*(nearPlane*farPlane) / neg_depth;

	m.array[0][0] = aspect / h;
	m.array[1][1] = tan(fov * PI_OVER_360);
	m.array[2][2] = 0.0f;

	m.array[2][3] = 1.0f / d;

	m.array[3][2] = 1.0f / e;
	m.array[3][3] = -c / (d * e);

	return m;
}

/*
And here's how we generate an inverse view matrix. It's pretty much
an exact inversion of the BuildViewMatrix function of the Camera class!
*/
Matrix4 CollisionDetection::GenerateInverseView(const PerspectiveCamera&c) {
	float pitch = c.GetPitch();
	float yaw	= c.GetYaw();
	Vector3 position = c.GetPosition();

	Matrix4 iview =
		Matrix::Translation(position) *
		Matrix::Rotation(yaw, Vector3(0, 1, 0)) *
		Matrix::Rotation(pitch, Vector3(1, 0, 0));

	return iview;
}


/*
If you've read through the Deferred Rendering tutorial you should have a pretty
good idea what this function does. It takes a 2D position, such as the mouse
position, and 'unprojects' it, to generate a 3D world space position for it.

Just as we turn a world space position into a clip space position by multiplying
it by the model, view, and projection matrices, we can turn a clip space
position back to a 3D position by multiply it by the INVERSE of the
view projection matrix (the model matrix has already been assumed to have
'transformed' the 2D point). As has been mentioned a few times, inverting a
matrix is not a nice operation, either to understand or code. But! We can cheat
the inversion process again, just like we do when we create a view matrix using
the camera.

So, to form the inverted matrix, we need the aspect and fov used to create the
projection matrix of our scene, and the camera used to form the view matrix.

*/
Vector3	CollisionDetection::UnprojectScreenPosition(Vector3 position, float aspect, float fov, const PerspectiveCamera&c) {
	//Create our inverted matrix! Note how that to get a correct inverse matrix,
	//the order of matrices used to form it are inverted, too.
	Matrix4 invVP = GenerateInverseView(c) * GenerateInverseProjection(aspect, fov, c.GetNearPlane(), c.GetFarPlane());

	Vector2i screenSize = Window::GetWindow()->GetScreenSize();

	//Our mouse position x and y values are in 0 to screen dimensions range,
	//so we need to turn them into the -1 to 1 axis range of clip space.
	//We can do that by dividing the mouse values by the width and height of the
	//screen (giving us a range of 0.0 to 1.0), multiplying by 2 (0.0 to 2.0)
	//and then subtracting 1 (-1.0 to 1.0).
	Vector4 clipSpace = Vector4(
		(position.x / (float)screenSize.x) * 2.0f - 1.0f,
		(position.y / (float)screenSize.y) * 2.0f - 1.0f,
		(position.z) - 1.0f,
		1.0f
	);

	//Then, we multiply our clipspace coordinate by our inverted matrix
	Vector4 transformed = invVP * clipSpace;

	//our transformed w coordinate is now the 'inverse' perspective divide, so
	//we can reconstruct the final world space by dividing x,y,and z by w.
	return Vector3(transformed.x / transformed.w, transformed.y / transformed.w, transformed.z / transformed.w);
}

