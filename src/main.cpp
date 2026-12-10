#include <cstdlib>
#include <iostream>
#include <string>
#include "game/game_engine.h"
#include "game/maze_generator.h"
#include "agent/dll_agent_adapter.h"
#include "renderer/sfml_renderer.h"

int main(int argc, char* argv[])
{
    GameEngine gameEngine;
    std::string title = "AD Framework";
    if (argc > 1)
    {
        char* end = nullptr;
        const auto parsed = (argc == 3 && std::string(argv[1]) == "--seed") ? std::strtoul(argv[2], &end, 10) : 0;
        if (!end || end == argv[2] || *end != '\0' || argv[2][0] == '-')
            return std::cerr << "Usage: AD_Framework.exe [--seed <number>]\n", 1;
        const auto seed = static_cast<std::uint32_t>(parsed);
        const auto maze = generateBraidedMaze(seed);
        const auto d = measureCaptureDistances(maze);
        gameEngine.loadMaze(maze);
        title += " | Seed " + std::to_string(seed) + " | P1 " + std::to_string(d.player1)
            + " / P2 " + std::to_string(d.player2) + " | Gap " + std::to_string(d.difference());
        std::cout << title << std::endl;
    }

    DllAgentAdapter player1;
    DllAgentAdapter player2;

    if (!player1.load(
            "simple_agent.dll",
            Map::width_,
            Map::height_
        ))
    {
        return 1;
    }

    if (!player2.load(
            "simple_agent.dll",
            Map::width_,
            Map::height_
        ))
    {
        return 1;
    }

    gameEngine.setAgents(
        &player1,
        &player2
    );

    SFMLRenderer renderer;

    if (!renderer.initialize())
        return 1;

    renderer.setTitle(title);
    while (renderer.isOpen())
    {
        renderer.processEvents();
        if (!renderer.isOpen())
            break;

        gameEngine.update();

        renderer.render(
            gameEngine.getState(),
            gameEngine.getMap()
        );

        renderer.renderAgentView(
            gameEngine.getAgent1Observation()
        );
    }

    return 0;
}