#include "Debug.h"
using namespace NCL;

std::vector<Debug::DebugStringEntry>	Debug::stringEntries;
std::vector<Debug::DebugLineEntry>		Debug::lineEntries;
std::vector<Debug::DebugTexEntry> Debug::texEntries;
std::vector<Debug::DebugCubeEntry> Debug::cubeEntries;
std::vector<Debug::DebugSphereEntry> Debug::sphereEntries;

SimpleFont* Debug::debugFont = nullptr;

const Vector4 Debug::RED = Vector4(1, 0, 0, 1);
const Vector4 Debug::GREEN = Vector4(0, 1, 0, 1);
const Vector4 Debug::BLUE = Vector4(0, 0, 1, 1);

const Vector4 Debug::BLACK = Vector4(0, 0, 0, 1);
const Vector4 Debug::WHITE = Vector4(1, 1, 1, 1);

const Vector4 Debug::YELLOW = Vector4(1, 1, 0, 1);
const Vector4 Debug::MAGENTA = Vector4(1, 0, 1, 1);
const Vector4 Debug::CYAN = Vector4(0, 1, 1, 1);

void Debug::Print(const std::string& text, const Vector2& pos, const Vector4& colour) {
	DebugStringEntry newEntry;

	newEntry.data = text;
	newEntry.position = pos;
	newEntry.colour = colour;

	stringEntries.emplace_back(newEntry);
}

void Debug::DrawLine(const Vector3& startpoint, const Vector3& endpoint, const Vector4& colour, float time) {
	DebugLineEntry newEntry;

	newEntry.start = startpoint;
	newEntry.end = endpoint;
	newEntry.colourA = colour;
	newEntry.colourB = colour;
	newEntry.time = time;

	lineEntries.emplace_back(newEntry);
}

void Debug::DrawCube(const Vector3& center, const Vector3& halfSizes, const Quaternion& orientation, const Vector4& colour, float time)
{
	DebugCubeEntry newEntry;

	newEntry.center = center;
	newEntry.halfSizes = halfSizes;
	newEntry.orientation = orientation;
	newEntry.colour = colour;
	newEntry.time = time;

	cubeEntries.emplace_back(newEntry);
}

void Debug::DrawSphere(const Vector3& center, const float radius, const Vector4& colour, float time)
{
	DebugSphereEntry newEntry;

	newEntry.center = center;
	newEntry.radius = radius;
	newEntry.colour = colour;
	newEntry.time = time;

	sphereEntries.emplace_back(newEntry);
}

void Debug::DrawAxisLines(const Matrix4& modelMatrix, float scaleBoost, float time) {
	Matrix4 local = modelMatrix;
	local.SetColumn(3, { 0.0f, 0.0f, 0.0f, 1.0f });

	Vector3 fwd = local * Vector4(0, 0, -1, 1.0f);
	Vector3 up = local * Vector4(0, 1, 0, 1.0f);
	Vector3 right = local * Vector4(1, 0, 0, 1.0f);

	Vector3 worldPos = modelMatrix.GetColumn(3);

	DrawLine(worldPos, worldPos + (right * scaleBoost), Debug::RED, time);
	DrawLine(worldPos, worldPos + (up * scaleBoost), Debug::GREEN, time);
	DrawLine(worldPos, worldPos + (fwd * scaleBoost), Debug::BLUE, time);
}

void Debug::UpdateRenderables(float dt) {
	TrimEntries(lineEntries, dt);
	TrimEntries(cubeEntries, dt);
	TrimEntries(sphereEntries, dt);

	stringEntries.clear();
	texEntries.clear();
}

void NCL::Debug::DrawTexture(const Texture& t, const Vector2 pos, const Vector2& scale, const Vector4& colour)
{
	DebugTexEntry newEntry;

	newEntry.t = &t;
	newEntry.position = pos;
	newEntry.scale = scale;
	newEntry.colour = colour;

	texEntries.push_back(newEntry);
}

SimpleFont* Debug::GetDebugFont() {
	return debugFont;
}

void Debug::CreateDebugFont(const std::string& dataFile, Texture& tex) {
	debugFont = new SimpleFont(dataFile, tex);
}

const std::vector<Debug::DebugStringEntry>& Debug::GetDebugStrings() {
	return stringEntries;
}

const std::vector<Debug::DebugLineEntry>& Debug::GetDebugLines() {
	return lineEntries;
}

const std::vector<Debug::DebugTexEntry>& NCL::Debug::GetDebugTex()
{
	return texEntries;
}
const std::vector<Debug::DebugCubeEntry>& NCL::Debug::GetDebugCubes()
{
	return cubeEntries;
}

const std::vector<Debug::DebugSphereEntry>& NCL::Debug::GetDebugSpheres()
{
	return sphereEntries;
}