#pragma once
#include "SimpleFont.h"

namespace NCL {
	using namespace NCL::Maths;
	using namespace NCL::Rendering;
	class Debug
	{
	public:
		struct DebugStringEntry {
			std::string	data;
			Vector2 position;
			Vector4 colour;
		};

		struct DebugTexEntry
		{
			const Texture* t;
			Vector2 position;
			Vector2 scale;
			Vector4 colour;
		};

		struct DebugLineEntry {
			Vector3 start;
			float	padding;
			Vector4 colourA;
			Vector3 end;
			float	time;
			Vector4 colourB;
		};

		struct DebugCubeEntry {
			Vector3 center; 
			Vector3 halfSizes;
			Quaternion orientation;
			Vector4 colour;
			float time;
		};

		struct DebugSphereEntry {
			Vector3 center;
			float radius;
			Vector4 colour;
			float time;
		};

		static void DrawTexture(const Texture& t, const Vector2 pos, const Vector2& scale, const Vector4& colour = Vector4(1, 1, 1, 1));
		static void Print(const std::string& text, const Vector2& pos, const Vector4& colour = Vector4(1, 1, 1, 1));
		static void DrawLine(const Vector3& startpoint, const Vector3& endpoint, const Vector4& colour = Vector4(1, 1, 1, 1), float time = 0.0f);
		static void DrawCube(const Vector3& center, const Vector3& halfSizes, const Quaternion& orientation, const Vector4& colour = GREEN, float time = 0.0f);
		static void DrawSphere(const Vector3& center, const float radius, const Vector4& colour = GREEN, float time = 0.0f);

		static void DrawAxisLines(const Matrix4& modelMatrix, float scaleBoost = 1.0f, float time = 0.0f);

		static void UpdateRenderables(float dt);

		static SimpleFont* GetDebugFont();

		static void CreateDebugFont(const std::string& dataFile, Texture& tex);

		static const std::vector<Debug::DebugStringEntry>& GetDebugStrings();
		static const std::vector<Debug::DebugLineEntry>& GetDebugLines();
		static const std::vector<Debug::DebugTexEntry>& GetDebugTex();
		static const std::vector<Debug::DebugCubeEntry>& GetDebugCubes();
		static const std::vector<Debug::DebugSphereEntry>& GetDebugSpheres();


		static const Vector4 RED;
		static const Vector4 GREEN;
		static const Vector4 BLUE;

		static const Vector4 BLACK;
		static const Vector4 WHITE;

		static const Vector4 YELLOW;
		static const Vector4 MAGENTA;
		static const Vector4 CYAN;

	protected:
		Debug() {}
		~Debug() {}


		static std::vector<DebugStringEntry>	stringEntries;
		static std::vector<DebugLineEntry>		lineEntries;
		static std::vector<DebugTexEntry> texEntries;
		static std::vector<DebugCubeEntry> cubeEntries;
		static std::vector<DebugSphereEntry> sphereEntries;

		static SimpleFont* debugFont;
		static Texture* fontTexture;


		template<typename T>
		static void TrimEntries(std::vector<T>& entries, const float dt)
		{
			int trim = 0;
			for (int i = 0; i < entries.size(); ) {
				T* e = &entries[i];
				e->time -= dt;
				if (e->time < 0) {
					trim++;
					entries[i] = entries[entries.size() - trim];
				}
				else {
					++i;
				}
				if (i + trim >= entries.size()) {
					break;
				}
			}
			entries.resize(entries.size() - trim);
		}
	};
}

