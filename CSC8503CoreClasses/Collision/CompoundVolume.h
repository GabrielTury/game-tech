#pragma once
#include "CollisionVolume.h"
#include "Transform.h"

namespace NCL
{
	class CompoundVolume : public CollisionVolume
	{
	public:
		struct Child
		{
			CollisionVolume* volume;
			CSC8503::Transform localTransform;
		};

		CompoundVolume();
		~CompoundVolume();

		void AddChild(CollisionVolume* volume, const CSC8503::Transform& localTransform);
		void AddChild(CollisionVolume* volume, const Maths::Vector3& localPosition, const Maths::Quaternion& localOrientation = Quaternion());

		const std::vector<Child>& GetChildren() const { return children; }

		CSC8503::Transform GetChildWorldTransform(const CSC8503::Transform& parentTransform,
			const Child& child) const;

		Maths::Vector3 GetWorldHalfDimensions(const CSC8503::Transform& parentTransform) const;

	protected:
		std::vector<Child> children;
	};
}
	