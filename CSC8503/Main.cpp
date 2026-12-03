#include "Window.h"

#include "Debug.h"

#include "./AI/StateMachines/StateMachine.h"
#include "./AI/StateMachines/State.hpp"
#include "./AI/StateMachines/StateTransition.h"

#include "./AI/Navigation/NavigationGrid.h"
#include "./AI/Navigation/NavigationMesh.h"

#include "TutorialGame.h"
#include "NetworkedGame.h"

#include "./AI/PushdownAutomata/PushdownMachine.h"
#include "./AI/PushdownAutomata/PushdownState.h"

#include "./AI/BehaviourTrees/BehaviourNode.h"
#include "./AI/BehaviourTrees/BehaviourSelector.h"
#include "./AI/BehaviourTrees/BehaviourSequence.h"
#include "./AI/BehaviourTrees/BehaviourAction.h"

#include "GameTechOpenGLRenderer.h"
#include "KeyboardMouseController.h"

#ifdef USE_OPENGL
#include "GameTechOpenGLRenderer.h"
#endif
#ifdef USE_VULKAN
#include "GameTechVulkanRenderer.h"
#endif


using namespace NCL;
using namespace CSC8503;

vector<Vector3> testNodes;
void TestPathfinding() {
	NavigationGrid grid("TestGrid1.txt");

	NavigationPath outPath;

	Vector3 startPos(80, 0, 10);
	Vector3 endPos(80, 0, 80);

	bool found = grid.FindPath(startPos, endPos, outPath);

	Vector3 pos;

	while (outPath.PopWaypoint(pos))
		testNodes.push_back(pos);

}

void DisplayPathfinding() {
	for (int i = 1; i < testNodes.size(); i++)
	{
		Vector3 a = testNodes[i - 1];
		Vector3 b = testNodes[i];

		Debug::DrawLine(a, b, Vector4(0, 1, 0, 1), 60.0f);
	}
}

void TestStateMachine() {
	StateMachine* testMachine = new StateMachine();
	int data = 0;

	State* A = new State([&](float dt)->void {
		std::cout << "I`m in state A!\n";
		data++;
		});

	State* B = new State([&](float dt)->void {
		std::cout << "I`m in state B!\n";
		data--;
		});

	StateTransition* stateAB = new StateTransition(A, B, [&](void)->bool {
		return data > 10;
		});
	StateTransition* stateBA = new StateTransition(B, A, [&](void)->bool {
		return data < 0;
		});

	testMachine->AddState(A);
	testMachine->AddState(B);
	testMachine->AddTransition(stateAB);
	testMachine->AddTransition(stateBA);

	for (int i = 0; i < 100; i++)
	{
		testMachine->Update(1.0f); 
	}
}

/*

The main function should look pretty familar to you!
We make a window, and then go into a while loop that repeatedly
runs our 'game' until we press escape. Instead of making a 'renderer'
and updating it, we instead make a whole game, and repeatedly update that,
instead. 

This time, we've added some extra functionality to the window class - we can
hide or show the 

*/
int main() {
	TestStateMachine();
	TestPathfinding();
	//DisplayPathfinding();

	NCL::WindowInitialisation windotInit{
		.width = 1280,
		.height = 720,
		.windowTitle = "CSC8503 Game technology!",
	};

	Window*w = Window::CreateGameWindow(windotInit);

	if (!w->HasInitialised()) {
		return -1;
	}	

	w->ShowOSPointer(false);
	w->LockMouseToWindow(true);

	std::unique_ptr<GameWorld>		world = std::make_unique<GameWorld>();
	std::unique_ptr<PhysicsSystem>	physics = std::make_unique<PhysicsSystem>(*world);

#ifdef USE_VULKAN
	std::unique_ptr<GameTechRendererInterface> renderer = std::make_unique<GameTechVulkanRenderer>(*world);
#endif
#ifdef USE_OPENGL
	std::unique_ptr<GameTechRendererInterface> renderer = std::make_unique<GameTechOpenGLRenderer>(*world);
#endif

	Debug::CreateDebugFont("PressStart2P.fnt", *renderer->LoadTexture("PressStart2P.png"));

	Controller* c = new KeyboardMouseController(*Window::GetKeyboard(), *Window::GetMouse());

	c->MapAxis(0, "Sidestep");
	c->MapAxis(1, "UpDown");
	c->MapAxis(2, "Forward");

	c->MapAxis(3, "XLook");
	c->MapAxis(4, "YLook");

#define GAME TutorialGame

	std::unique_ptr<GAME> game = std::make_unique<GAME>(*world, *renderer, *physics, *c);

	w->GetTimer().GetTimeDeltaSeconds(); //Clear the timer so we don't get a larget first dt!
	while (w->UpdateWindow() && !Window::GetKeyboard()->KeyDown(KeyCodes::ESCAPE)) {
		float dt = w->GetTimer().GetTimeDeltaSeconds();
		if (dt > 0.1f) {
			std::cout << "Skipping large time delta" << std::endl;
			continue; //must have hit a breakpoint or something to have a 1 second frame time!
		}
		if (Window::GetKeyboard()->KeyPressed(KeyCodes::PRIOR)) {
			w->ShowConsole(true);
		}
		if (Window::GetKeyboard()->KeyPressed(KeyCodes::NEXT)) {
			w->ShowConsole(false);
		}

		if (Window::GetKeyboard()->KeyPressed(KeyCodes::T)) {
			w->SetWindowPosition(0, 0);
		}

		w->SetTitle("Gametech frame time:" + std::to_string(1000.0f * dt));

		game->UpdateGame(dt);
		world->UpdateWorld(dt);
		physics->Update(dt);
		game->PostPhysicsUpdate();

		renderer->RenderFrame(dt);

		Debug::UpdateRenderables(dt);
	}
	Window::DestroyGameWindow();
}