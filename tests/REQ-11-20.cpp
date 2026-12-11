#include <gtest/gtest.h>
#include <iostream>
#include "game/game_engine.h"
#include "renderer/sfml_renderer.h"

class TestAgent : public IAgent
{
public:
    AgentObservation observation;
    AgentAction action = AgentAction::Wait;
    AgentAction lastExecutedAction = AgentAction::Wait;

    AgentAction getAction(const AgentObservation& observe) override
    {
        observation = observe;
        return action;
    }

    void onActionExecuted(AgentAction executedAction) override
    {
        lastExecutedAction = executedAction;
    }
};

class GameEngineTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        engine.setAgents(&agent1, &agent2);
        engine.update();
        engine.update();
        engine.update();
        ASSERT_EQ(engine.getGameState(), GameStates::Running);
        build_map();
        setPositions({4,3}, {12,7});
    }

    void setCell(int x, int y, CellState cell)
    {
        engine.map_.setCell(x, y, cell);
    }

    void setPositions(Position position1, Position position2)
    {
        engine.agent1_.setPosition(position1);
        engine.agent2_.setPosition(position2);
        engine.syncGameState();
    }

    CellState getCell(int x, int y)
    {
        return engine.map_.getCell(x, y);
    }

    void assertObservationMatchesMap(
        const AgentObservation& observation,
        Position agentPosition,
        FlagId carriedFlag,
        Position enemyPosition,
        FlagId enemyCarriedFlag)
    {
        ASSERT_EQ(observation.getVisibleCell(AgentObservation::CENTER_INDEX),
                  withAgent(getCell(agentPosition.x, agentPosition.y), carriedFlag));

        uint32_t index = 0;
        for (int dy = -AgentObservation::VISION_RADIUS;
             dy <= AgentObservation::VISION_RADIUS;
             ++dy)
        {
            for (int dx = -AgentObservation::VISION_RADIUS;
                 dx <= AgentObservation::VISION_RADIUS;
                 ++dx, ++index)
            {
                const Position position{
                    agentPosition.x + dx,
                    agentPosition.y + dy
                };
                CellState expected = getCell(position.x, position.y);

                if (position == agentPosition)
                    expected = withAgent(expected, carriedFlag);
                else if (position == enemyPosition)
                    expected = withAgent(expected, enemyCarriedFlag);

                EXPECT_EQ(observation.getVisibleCell(index), expected)
                    << "Unexpected cell at vision index " << index;
            }
        }
    }

    void build_map()
    {
        for (int i = 0; i < 16; i++) {
            for (int j = 0; j < 10; j++) {
                if (j == 0 || i == 0 || i == 15 || j == 9)
                    setCell(i, j, CellState::Wall);
                else
                    setCell(i, j, CellState::Ground);
            }
        }
    }

    TestAgent agent1;
    TestAgent agent2;
    GameEngine engine;
};

TEST_F(GameEngineTest, F012_RelativeObjects)
{
    RecordProperty("requirements", "REQ-F-012");
    setPositions({4,3}, {6,3});
    setCell(5, 3, CellState::GroundFlag1);
    setCell(4, 2, CellState::Wall);
    const auto center = AgentObservation::CENTER_INDEX;
    const auto radius = AgentObservation::VISION_RADIUS;

    engine.update();

    ASSERT_EQ(agent1.observation.getVisibleCell(center), CellState::GroundAgent);
    ASSERT_EQ(agent2.observation.getVisibleCell(center), CellState::GroundAgent);
    ASSERT_EQ(agent1.observation.getVisibleCell(center + 1), CellState::GroundFlag1);
    ASSERT_EQ(agent2.observation.getVisibleCell(center - 1), CellState::GroundFlag1);
    ASSERT_EQ(agent1.observation.getVisibleCell(center - AgentObservation::VISION_SIZE), CellState::Wall);
    ASSERT_EQ(agent1.observation.getApiSnapshot().cells[radius][radius + 1] & CELLCONTENT_OWN_FLAG, CELLCONTENT_OWN_FLAG);
    ASSERT_EQ(agent2.observation.getApiSnapshot().cells[radius][radius - 1] & CELLCONTENT_ENEMY_FLAG, CELLCONTENT_ENEMY_FLAG);

    agent1.action = AgentAction::MoveLeft;
    engine.update();
    ASSERT_EQ(engine.getState().player1, (Position{3,3}));

    agent1.action = AgentAction::Wait;
    engine.update();

    ASSERT_EQ(agent1.observation.getVisibleCell(center + 2), CellState::GroundFlag1);
    ASSERT_EQ(agent2.observation.getVisibleCell(center - 1), CellState::GroundFlag1);
}

TEST_F(GameEngineTest, F013_NoOutsideInformation)
{
    RecordProperty("requirements", "REQ-F-013");
    const auto radius = AgentObservation::VISION_RADIUS;
    setCell(4 - radius, 3, CellState::GroundFlag2);
    engine.update();
    ASSERT_EQ(agent1.observation.getVisibleCell(AgentObservation::CENTER_INDEX - radius), CellState::GroundFlag2);

    agent1.action = AgentAction::MoveRight;
    engine.update();
    ASSERT_EQ(engine.getState().player1, (Position{5,3}));

    agent1.action = AgentAction::Wait;
    engine.update();
    const auto observation = agent1.observation;

    for (uint32_t index = 0; index < AgentObservation::VISIBLE_CELL_COUNT; index++) {
        ASSERT_NE(observation.getVisibleCell(index), CellState::GroundFlag2);
        ASSERT_EQ(observation.getApiSnapshot().cells[index / AgentObservation::VISION_SIZE][index % AgentObservation::VISION_SIZE] & CELLCONTENT_ENEMY_FLAG, 0u);
    }
    setCell(4 - radius, 3, CellState::Wall);
    engine.update();

    for (uint32_t index = 0; index < AgentObservation::VISIBLE_CELL_COUNT; index++) {
        ASSERT_EQ(agent1.observation.getVisibleCell(index), observation.getVisibleCell(index));
        ASSERT_EQ(agent1.observation.getApiSnapshot().cells[index / AgentObservation::VISION_SIZE][index % AgentObservation::VISION_SIZE],
                  observation.getApiSnapshot().cells[index / AgentObservation::VISION_SIZE][index % AgentObservation::VISION_SIZE]);
    }
}

TEST_F(GameEngineTest, F014_Exploration)
{
    RecordProperty("requirements", "REQ-F-014");
    const auto radius = AgentObservation::VISION_RADIUS;
    setCell(4 + radius + 1, 3, CellState::GroundFlag2);
    engine.update();

    for (uint32_t index = 0; index < AgentObservation::VISIBLE_CELL_COUNT; index++) {
        ASSERT_NE(agent1.observation.getVisibleCell(index), CellState::GroundFlag2);
        ASSERT_EQ(agent1.observation.getApiSnapshot().cells[index / AgentObservation::VISION_SIZE][index % AgentObservation::VISION_SIZE] & CELLCONTENT_ENEMY_FLAG, 0u);
    }

    agent1.action = AgentAction::MoveRight;
    engine.update();
    ASSERT_EQ(engine.getState().player1, (Position{5,3}));

    agent1.action = AgentAction::Wait;
    engine.update();

    ASSERT_EQ(agent1.observation.getVisibleCell(AgentObservation::CENTER_INDEX + radius), CellState::GroundFlag2);
    ASSERT_EQ(agent1.observation.getApiSnapshot().cells[radius][radius + radius] & CELLCONTENT_ENEMY_FLAG, CELLCONTENT_ENEMY_FLAG);
}

TEST_F(GameEngineTest, F015_ProtectionRadius)
{
    RecordProperty("requirements", "REQ-F-015");
    setPositions({4,3}, {6,3});
    agent1.action = AgentAction::MoveRight;
    engine.update();

    ASSERT_EQ(engine.getState().player1, (Position{4,3}));
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::Wait);

    agent1.action = AgentAction::MoveDownRight;
    engine.update();

    ASSERT_EQ(engine.getState().player1, (Position{4,3}));
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::Wait);

    agent1.action = AgentAction::MoveLeft;
    engine.update();

    ASSERT_EQ(engine.getState().player1, (Position{3,3}));
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::MoveLeft);

    agent1.action = AgentAction::MoveRight;
    engine.update();

    ASSERT_EQ(engine.getState().player1, (Position{4,3}));
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::MoveRight);
}

TEST_F(GameEngineTest, F_016_RejectMoveIntoProtectionRadius)
{
    RecordProperty("reuirements", "REQ-F-016");
    setPositions({4,3}, {6,3});
    agent1.action = AgentAction::MoveRight;
    agent2.action = AgentAction::MoveLeft;
    engine.update();

    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::Wait);
    ASSERT_EQ(agent2.lastExecutedAction, AgentAction::Wait);

}

TEST_F(GameEngineTest, F_017_F_019_ImpossibleMove)
{
    RecordProperty("requirements", "REQ-F-017");
    SetUp();
    setCell(0,1, CellState::Wall);
    engine.update();
    setPositions({1,1}, {10,10});
    agent1.action = AgentAction::MoveLeft;
    agent2.action = AgentAction::MoveRight;
    const auto center = AgentObservation::CENTER_INDEX;
    //EXPECT_EQ(agent1.observation.getVisibleCell(center - 1), CellState::Wall);
    ASSERT_EQ(engine.getState().player1, (Position{1,1}));
    engine.update();
    EXPECT_EQ(agent1.observation.getVisibleCell(center - 1), CellState::Wall);
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::Wait);
}

TEST_F(GameEngineTest, F_018_DontChangePositionAfterInvalidMove)
{
    RecordProperty("requirements", "REQ-F-018");
    SetUp();
    build_map();
    engine.update();
    setPositions({1,1}, {10,10});
    agent1.action = AgentAction::MoveLeft;
    agent2.action = AgentAction::MoveRight;
    engine.update();
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::Wait);
}

TEST_F(GameEngineTest, F_020_FlagAsDistinctObjects_F_021_EngineManagesFlags)
{
    RecordProperty("requirements", "REQ-F-020, REQ-F-021");
    SetUp();
    build_map();
    setPositions({1,1}, {3,3});
    setCell(1,2, CellState::GroundFlag1);
    setCell(3,2, CellState::GroundFlag2);
    engine.update();
    agent1.action = AgentAction::MoveDown;
    agent2.action = AgentAction::MoveUp;
    engine.update();
    agent1.action = AgentAction::TakeFlag;
    agent2.action = AgentAction::TakeFlag;
    engine.update();
    FlagId a1_carry = engine.getState().player1CarriedFlag;
    ASSERT_EQ(a1_carry, FlagId::Team1);
    FlagId a2_carry = engine.getState().player2CarriedFlag;
    ASSERT_EQ(a2_carry, FlagId::Team2);
    agent1.action = AgentAction::MoveUp;
    agent2.action = AgentAction::MoveDown;
    engine.update();
    agent1.action = AgentAction::DropFlag;
    agent2.action = AgentAction::DropFlag;
    engine.update();
    agent1.action = AgentAction::MoveRight;
    agent1.action = AgentAction::MoveLeft;
    ASSERT_EQ(getCell(1,1), CellState::GroundFlag1);
    ASSERT_EQ(getCell(3,3), CellState::GroundFlag2);
}

TEST_F(GameEngineTest, F_022_AgentOnlySeesFlagWhenWithinRange)
{
    RecordProperty("requirements", "REQ-F-020, REQ-F-021");
    SetUp();
    build_map();
    setPositions({1,1}, {1,3});
    setCell(4,2, CellState::GroundFlag1);
    bool is_Flag;
    const auto observation = engine.getAgent1Observation();
    for (int i = 0; i < 25; i++)
    {
        if (observation.getVisibleCell(i) != CellState::GroundFlag1)
        {
            is_Flag = false;
        }
        else
        {
            is_Flag = true;
        }
        ASSERT_FALSE(is_Flag);
    }
    //ASSERT_EQ(observation.getVisibleCell(AgentObservation::CENTER_INDEX + 7), CellState::Ground);
    agent1.action = AgentAction::MoveRight;
    agent2.action = AgentAction::Wait;
    engine.update();
    const auto observation2 = engine.getAgent1Observation();
    ASSERT_EQ(observation2.getVisibleCell(AgentObservation::CENTER_INDEX + 7), CellState::GroundFlag1);

}

TEST_F(GameEngineTest, F_023_024_DefineTargetPositionAndRegisterInteractionsWithTheFlag)
{
    RecordProperty("requirements", "REQ-F-023, REQ-F-24");
    SetUp();
    build_map();
    setPositions({1,1}, {3,3});
    setCell(1,2, CellState::GroundFlag2);
    setCell(3,2, CellState::GroundFlag1);
    setCell(1,3, CellState::Base);
    ASSERT_TRUE(engine.setFlagTarget(FlagId::Team2, Position{1,3}));
    ASSERT_FALSE(engine.getState().flag2Delivered);
    engine.update();
    agent1.action =  AgentAction::MoveDown;
    agent2.action = AgentAction::MoveUp;
    engine.update();
    agent1.action = AgentAction::TakeFlag;
    agent2.action = AgentAction::TakeFlag;
    engine.update();
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::TakeFlag);
    ASSERT_EQ(agent2.lastExecutedAction, AgentAction::TakeFlag);
    agent1.action = AgentAction::MoveDown;
    agent2.action = AgentAction::MoveRight;
    engine.update();
    ASSERT_EQ(engine.getState().player1CarriedFlag, FlagId::Team2);
    agent1.action = AgentAction::DropFlag;
    agent2.action = AgentAction::Wait;
    engine.update();
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::DropFlag);
    ASSERT_TRUE(engine.getState().flag2Delivered);
    ASSERT_EQ(engine.getGameState(), GameStates::Finished);


}

TEST_F(GameEngineTest, F_025_DiscreteMoves)
{
    RecordProperty("requirements", "REQ-F-025");
    SetUp();
    build_map();
    setPositions({1,1}, {5,5});
    setCell(1,2, CellState::GroundFlag2);
    setCell(5,4, CellState::GroundFlag1);
    setCell(1,3, CellState::Base);
    ASSERT_TRUE(engine.setFlagTarget(FlagId::Team2, Position{1,3}));
    ASSERT_FALSE(engine.getState().flag2Delivered);
    engine.update();
    agent1.action =  AgentAction::MoveDown;
    agent2.action = AgentAction::MoveUp;
    engine.update();
    agent1.action = AgentAction::TakeFlag;
    agent2.action = AgentAction::TakeFlag;
    engine.update();
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::TakeFlag);
    ASSERT_EQ(agent2.lastExecutedAction, AgentAction::TakeFlag);
    agent1.action = AgentAction::MoveRight;
    agent2.action = AgentAction::MoveLeft;
    engine.update();
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::MoveRight);
    ASSERT_EQ(agent2.lastExecutedAction, AgentAction::MoveLeft);
    ASSERT_EQ(engine.getState().player1CarriedFlag, FlagId::Team2);
    agent1.action = AgentAction::MoveDownLeft;
    agent2.action = AgentAction::MoveDownRight;
    engine.update();
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::MoveDownLeft);
    ASSERT_EQ(agent2.lastExecutedAction, AgentAction::MoveDownRight);
    agent1.action = AgentAction::MoveUpRight;
    agent2.action = AgentAction::MoveUpLeft;
    engine.update();
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::MoveUpRight);
    ASSERT_EQ(agent2.lastExecutedAction, AgentAction::MoveUpLeft);
    agent1.action = AgentAction::DropFlag;
    agent2.action = AgentAction::Wait;
    engine.update();
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::DropFlag);
    ASSERT_EQ(agent2.lastExecutedAction, AgentAction::Wait);


}

TEST_F(GameEngineTest, F_027_ProtectionRadiusAndSight)
{
    RecordProperty("requirements", "REQ-F-027");
    ASSERT_EQ(AgentObservation::VISION_RADIUS, 2);

    struct MoveCase
    {
        Position position2;
        AgentAction action1;
        AgentAction action2;
    };
    const MoveCase cases[]{
        {{6,2}, AgentAction::MoveUp, AgentAction::MoveDown},
        {{8,2}, AgentAction::MoveUpRight, AgentAction::MoveDownLeft},
        {{8,4}, AgentAction::MoveRight, AgentAction::MoveLeft},
        {{8,6}, AgentAction::MoveDownRight, AgentAction::MoveUpLeft},
        {{6,6}, AgentAction::MoveDown, AgentAction::MoveUp},
        {{4,6}, AgentAction::MoveDownLeft, AgentAction::MoveUpRight},
        {{4,4}, AgentAction::MoveLeft, AgentAction::MoveRight},
        {{4,2}, AgentAction::MoveUpLeft, AgentAction::MoveDownRight}
    };
    const Position position1{6,4};

    for (const MoveCase& testCase : cases)
    {
        SCOPED_TRACE(::testing::Message()
                     << "agent2=(" << testCase.position2.x << "," << testCase.position2.y << ")");
        setPositions(position1, testCase.position2);
        agent1.action = testCase.action1;
        agent2.action = testCase.action2;
        engine.update();

        EXPECT_EQ(agent1.lastExecutedAction, AgentAction::Wait);
        EXPECT_EQ(agent2.lastExecutedAction, AgentAction::Wait);
        EXPECT_EQ(engine.getState().player1, position1);
        EXPECT_EQ(engine.getState().player2, testCase.position2);

        assertObservationMatchesMap(agent1.observation, position1, FlagId::None,
                                    testCase.position2, FlagId::None);
        assertObservationMatchesMap(agent2.observation, testCase.position2, FlagId::None,
                                    position1, FlagId::None);
    }
}


TEST_F(GameEngineTest, DISABLED_F_028_F_029_GraphicalStateAndPixelArt)
{
    RecordProperty("requirements", "REQ-F-028, REQ-F-029");
    RecordProperty("verification", "SFML scenario with state assertions; manual pixel-art inspection");

    const Position base1{4,5};
    const Position base2{11,5};
    const Position flag2Position{4,4};
    const Position flag1Position{11,4};
    setCell(base1.x, base1.y, CellState::Base);
    setCell(base2.x, base2.y, CellState::Base);
    setCell(flag2Position.x, flag2Position.y, CellState::GroundFlag2);
    setCell(flag1Position.x, flag1Position.y, CellState::GroundFlag1);
    setPositions(base1, base2);
    ASSERT_TRUE(engine.setFlagTarget(FlagId::Team2, base1));
    ASSERT_TRUE(engine.setFlagTarget(FlagId::Team1, base2));

    SFMLRenderer renderer;
    ASSERT_TRUE(renderer.initialize());

    const auto showState = [&](sf::Time duration)
    {
        sf::Clock clock;
        do
        {
            renderer.processEvents();
            if (!renderer.isOpen())
                return false;
            renderer.render(engine.getState(), engine.getMap());
            renderer.renderAgentView(engine.getAgent1Observation());
        } while (clock.getElapsedTime() < duration);
        return true;
    };

    std::cout << "\nF028/F029 visual inspection: check both agents, bases and flags,\n"
              << "movement, carried/dropped flags and the current Agent 1 view.\n"
              << "Pixel-art style must be assessed manually; a passing test only\n"
              << "confirms the scenario completed with the expected game states.\n";
    ASSERT_TRUE(showState(sf::seconds(1.0f))) << "Visual inspection closed early";

    struct Step
    {
        const char* description;
        AgentAction action1;
        AgentAction action2;
        Position position1;
        Position position2;
    };

    const auto runStep = [&](const Step& step, FlagId carried1, FlagId carried2)
    {
        SCOPED_TRACE(step.description);
        ASSERT_EQ(engine.getGameState(), GameStates::Running);
        std::cout << "  " << step.description << std::endl;
        agent1.action = step.action1;
        agent2.action = step.action2;
        engine.update();

        ASSERT_EQ(agent1.lastExecutedAction, step.action1);
        ASSERT_EQ(agent2.lastExecutedAction, step.action2);
        ASSERT_EQ(engine.getState().player1, step.position1);
        ASSERT_EQ(engine.getState().player2, step.position2);
        ASSERT_EQ(engine.getState().player1CarriedFlag, carried1);
        ASSERT_EQ(engine.getState().player2CarriedFlag, carried2);
        ASSERT_TRUE(showState(sf::milliseconds(600))) << "Visual inspection closed early";
    };

    ASSERT_NO_FATAL_FAILURE(runStep(
        {"Wait on both bases", AgentAction::Wait, AgentAction::Wait, base1, base2},
        FlagId::None, FlagId::None));

    const Step moves[]{
        {"Up / Up", AgentAction::MoveUp, AgentAction::MoveUp, {0,-1}, {0,-1}},
        {"Up-left / Up-right", AgentAction::MoveUpLeft, AgentAction::MoveUpRight, {-1,-2}, {1,-2}},
        {"Left / Right", AgentAction::MoveLeft, AgentAction::MoveRight, {-2,-2}, {2,-2}},
        {"Down-left / Down-right", AgentAction::MoveDownLeft, AgentAction::MoveDownRight, {-3,-1}, {3,-1}},
        {"Down / Down", AgentAction::MoveDown, AgentAction::MoveDown, {-3,0}, {3,0}},
        {"Down-right / Down-left", AgentAction::MoveDownRight, AgentAction::MoveDownLeft, {-2,1}, {2,1}},
        {"Right / Left", AgentAction::MoveRight, AgentAction::MoveLeft, {-1,1}, {1,1}},
        {"Up-right / Up-left", AgentAction::MoveUpRight, AgentAction::MoveUpLeft, {0,0}, {0,0}}
    };

    for (bool carrying : {false, true})
    {
        const Position start1 = engine.getState().player1;
        const Position start2 = engine.getState().player2;
        const FlagId carried1 = carrying ? FlagId::Team2 : FlagId::None;
        const FlagId carried2 = carrying ? FlagId::Team1 : FlagId::None;
        SCOPED_TRACE(carrying ? "With flags" : "Without flags");

        for (const Step& move : moves)
        {
            const Step step{
                move.description, move.action1, move.action2,
                {start1.x + move.position1.x, start1.y + move.position1.y},
                {start2.x + move.position2.x, start2.y + move.position2.y}
            };
            ASSERT_NO_FATAL_FAILURE(runStep(step, carried1, carried2));
            ASSERT_EQ(engine.getGameState(), GameStates::Running);
            ASSERT_EQ(getCell(base1.x, base1.y), CellState::Base);
            ASSERT_EQ(getCell(base2.x, base2.y), CellState::Base);
            ASSERT_EQ(getCell(flag2Position.x, flag2Position.y),
                      carrying ? CellState::Ground : CellState::GroundFlag2);
            ASSERT_EQ(getCell(flag1Position.x, flag1Position.y),
                      carrying ? CellState::Ground : CellState::GroundFlag1);
        }

        if (!carrying)
        {
            ASSERT_NO_FATAL_FAILURE(runStep(
                {"Move onto flags", AgentAction::MoveUp, AgentAction::MoveUp,
                 flag2Position, flag1Position}, FlagId::None, FlagId::None));
            ASSERT_NO_FATAL_FAILURE(runStep(
                {"Take flags", AgentAction::TakeFlag, AgentAction::TakeFlag,
                 flag2Position, flag1Position}, FlagId::Team2, FlagId::Team1));
            ASSERT_EQ(getCell(flag2Position.x, flag2Position.y), CellState::Ground);
            ASSERT_EQ(getCell(flag1Position.x, flag1Position.y), CellState::Ground);
        }
    }

    ASSERT_NO_FATAL_FAILURE(runStep(
        {"Drop flags on ground", AgentAction::DropFlag, AgentAction::DropFlag,
         flag2Position, flag1Position}, FlagId::None, FlagId::None));
    ASSERT_EQ(getCell(flag2Position.x, flag2Position.y), CellState::GroundFlag2);
    ASSERT_EQ(getCell(flag1Position.x, flag1Position.y), CellState::GroundFlag1);
    ASSERT_FALSE(engine.getState().flag1Delivered);
    ASSERT_FALSE(engine.getState().flag2Delivered);

    ASSERT_NO_FATAL_FAILURE(runStep(
        {"Leave dropped flags visible", AgentAction::MoveDown, AgentAction::MoveDown,
         base1, base2}, FlagId::None, FlagId::None));
    ASSERT_NO_FATAL_FAILURE(runStep(
        {"Return to flags", AgentAction::MoveUp, AgentAction::MoveUp,
         flag2Position, flag1Position}, FlagId::None, FlagId::None));
    ASSERT_NO_FATAL_FAILURE(runStep(
        {"Take flags again", AgentAction::TakeFlag, AgentAction::TakeFlag,
         flag2Position, flag1Position}, FlagId::Team2, FlagId::Team1));
    ASSERT_NO_FATAL_FAILURE(runStep(
        {"Carry flags onto bases", AgentAction::MoveDown, AgentAction::MoveDown,
         base1, base2}, FlagId::Team2, FlagId::Team1));
    ASSERT_NO_FATAL_FAILURE(runStep(
        {"Deliver flags on bases", AgentAction::DropFlag, AgentAction::DropFlag,
         base1, base2}, FlagId::None, FlagId::None));
    ASSERT_EQ(getCell(base1.x, base1.y), CellState::BaseFlag2);
    ASSERT_EQ(getCell(base2.x, base2.y), CellState::BaseFlag1);
    ASSERT_TRUE(engine.getState().flag1Delivered);
    ASSERT_TRUE(engine.getState().flag2Delivered);
    ASSERT_EQ(engine.getGameState(), GameStates::Finished);
    ASSERT_TRUE(showState(sf::seconds(2.0f))) << "Visual inspection closed early";
}

TEST_F(GameEngineTest, F_033_InvalidActionsLeaveWorldUnchanged)
{
    RecordProperty("requirements", "REQ-F-033");
    setCell(5, 3, CellState::GroundFlag2);
    setCell(11, 7, CellState::GroundFlag1);
    const Map mapBefore = engine.getMap();
    agent1.action = static_cast<AgentAction>(-1);
    agent2.action = static_cast<AgentAction>(255);

    engine.update();

    EXPECT_EQ(agent1.lastExecutedAction, AgentAction::Wait);
    EXPECT_EQ(agent2.lastExecutedAction, AgentAction::Wait);
    EXPECT_EQ(engine.getState().player1, (Position{4,3}));
    EXPECT_EQ(engine.getState().player2, (Position{12,7}));
    EXPECT_EQ(engine.getState().player1CarriedFlag, FlagId::None);
    EXPECT_EQ(engine.getState().player2CarriedFlag, FlagId::None);
    EXPECT_FALSE(engine.getState().flag1Delivered);
    EXPECT_FALSE(engine.getState().flag2Delivered);
    EXPECT_EQ(engine.getGameState(), GameStates::Running);
    for (int y = 0; y < static_cast<int>(Map::height_); ++y)
        for (int x = 0; x < static_cast<int>(Map::width_); ++x)
            EXPECT_EQ(getCell(x, y), mapBefore.getCell(x, y));

    agent1.action = AgentAction::MoveRight;
    agent2.action = AgentAction::MoveLeft;
    engine.update();

    EXPECT_EQ(agent1.lastExecutedAction, AgentAction::MoveRight);
    EXPECT_EQ(agent2.lastExecutedAction, AgentAction::MoveLeft);
    EXPECT_EQ(engine.getState().player1, (Position{5,3}));
    EXPECT_EQ(engine.getState().player2, (Position{11,7}));
    EXPECT_EQ(engine.getGameState(), GameStates::Running);
    ASSERT_TRUE(agent1.observation.getLastActionResult().has_value());
    ASSERT_TRUE(agent2.observation.getLastActionResult().has_value());
    EXPECT_FALSE(agent1.observation.getLastActionResult()->wasSuccessful());
    EXPECT_FALSE(agent2.observation.getLastActionResult()->wasSuccessful());
}

TEST_F(GameEngineTest, F_034_F_035_F_036_OneFlagAndExplicitDelivery)
{
    RecordProperty("requirements", "REQ-F-034, REQ-F-035, REQ-F-036");
    setCell(5, 3, CellState::GroundFlag2);
    setCell(6, 3, CellState::GroundFlag1);
    setCell(6, 4, CellState::Base);
    ASSERT_TRUE(engine.setFlagTarget(FlagId::Team2, {6,4}));

    agent1.action = AgentAction::MoveRight;
    engine.update();
    ASSERT_EQ(engine.getState().player1, (Position{5,3}));
    ASSERT_EQ(engine.getState().player1CarriedFlag, FlagId::None);
    ASSERT_EQ(getCell(5, 3), CellState::GroundFlag2);

    agent1.action = AgentAction::TakeFlag;
    engine.update();
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::TakeFlag);
    ASSERT_EQ(engine.getState().player1CarriedFlag, FlagId::Team2);
    ASSERT_EQ(getCell(5, 3), CellState::Ground);

    agent1.action = AgentAction::MoveRight;
    engine.update();
    ASSERT_EQ(engine.getState().player1, (Position{6,3}));
    agent1.action = AgentAction::TakeFlag;
    engine.update();
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::Wait);
    ASSERT_EQ(engine.getState().player1CarriedFlag, FlagId::Team2);
    ASSERT_EQ(getCell(6, 3), CellState::GroundFlag1);

    agent1.action = AgentAction::MoveDown;
    engine.update();
    ASSERT_EQ(engine.getState().player1, (Position{6,4}));
    ASSERT_EQ(engine.getState().player1CarriedFlag, FlagId::Team2);
    ASSERT_FALSE(engine.getState().flag2Delivered);
    ASSERT_EQ(engine.getGameState(), GameStates::Running);
    agent1.action = AgentAction::Wait;
    engine.update();
    ASSERT_EQ(engine.getState().player1CarriedFlag, FlagId::Team2);
    ASSERT_EQ(getCell(6, 4), CellState::Base);
    ASSERT_FALSE(engine.getState().flag2Delivered);
    ASSERT_EQ(engine.getGameState(), GameStates::Running);

    agent1.action = AgentAction::DropFlag;
    engine.update();
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::DropFlag);
    ASSERT_EQ(engine.getState().player1CarriedFlag, FlagId::None);
    ASSERT_EQ(getCell(6, 4), CellState::BaseFlag2);
    ASSERT_EQ(getCell(6, 3), CellState::GroundFlag1);
    ASSERT_TRUE(engine.getState().flag2Delivered);
    ASSERT_FALSE(engine.getState().flag1Delivered);
    ASSERT_EQ(engine.getGameState(), GameStates::Finished);
}
