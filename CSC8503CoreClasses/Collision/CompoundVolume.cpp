#include "CompoundVolume.h"
#include "AABBVolume.h"
#include "OBBVolume.h"
#include "SphereVolume.h"
#include "CapsuleVolume.h"
#include "Maths.h"

#include <algorithm>
#include <cmath>

using namespace NCL;
using namespace NCL::CSC8503;

CompoundVolume::CompoundVolume()
{
	type = VolumeType::Compound;
}

CompoundVolume::~CompoundVolume()
{
	for (Child& child : children) {
		delete child.volume;
	}
}

void CompoundVolume::AddChild(CollisionVolume* volume, const Transform& localTransform) 
{
	children.push_back({ volume, localTransform });
}

void CompoundVolume::AddChild(CollisionVolume* volume, const Vector3& localPosition, const Quaternion& localOrientation)
{
    Transform local;
    local.SetPosition(localPosition);
    local.SetOrientation(localOrientation);
    AddChild(volume, local);
}

Transform CompoundVolume::GetChildWorldTransform(const Transform& parentTransform, const Child& child) const {

    Transform world;

    Vector3 localPos = child.localTransform.GetPosition();
    Quaternion localOrientation = child.localTransform.GetOrientation();

    world.SetPosition(parentTransform.GetPosition() + parentTransform.GetOrientation() * localPos); //Transforming local to world pos by applying parent's orientation to localPos

    world.SetOrientation(parentTransform.GetOrientation() * localOrientation);

    return world;
}

static Vector3 GetChildHalfDimensions(const CollisionVolume& volume, const Quaternion& orientation)
{
    switch (volume.type)
    {
        case VolumeType::AABB:
            return((const AABBVolume&)volume).GetHalfDimensions();
    
        case VolumeType::Sphere:
        {
            float r = ((const SphereVolume&)volume).GetRadius();
            return Vector3(r, r, r);
        }

        case VolumeType::OBB:
        {
            Vector3 half = ((const OBBVolume&)volume).GetHalfDimensions();
            Matrix3 rotation = Quaternion::RotationMatrix<Matrix3>(orientation);
            return Matrix::Absolute(rotation) * half; //Returns with obb rotation
        }

        default: return Vector3();
    }
}

Vector3 CompoundVolume::GetWorldHalfDimensions(const Transform& parentTransform) const 
{
    Vector3 halfSizes;

    for (const Child& child : children)
    {
        Transform childWorld = GetChildWorldTransform(parentTransform, child);

        Vector3 offset = childWorld.GetPosition() - parentTransform.GetPosition();

        Vector3 childHalf = GetChildHalfDimensions(*child.volume, childWorld.GetOrientation());

        for (int i = 0; i < 3; ++i) 
        {
            halfSizes[i] = std::max(halfSizes[i], std::fabs(offset[i]) + childHalf[i]);
        }
    }

    return halfSizes;
}