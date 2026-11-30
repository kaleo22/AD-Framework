#include <gtest/gtest.h>
#include "game/game_engine.h"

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

TEST_F(GameEngineTest, F_017_ImpossibleMove)
{
    RecordProperty("requirements", "REQ-F-017");
    SetUp();
    engine.update();
    setPositions({1,1}, {10,10});
    agent1.action = AgentAction::MoveLeft;
    agent2.action = AgentAction::MoveRight;
    const auto center = AgentObservation::CENTER_INDEX;
    EXPECT_EQ(agent1.observation.getVisibleCell(center - 2), CellState::Wall);
    ASSERT_EQ(engine.getState().player1, (Position{1,1}));
    engine.update();
    EXPECT_EQ(agent1.observation.getVisibleCell(center - 2), CellState::Wall);
    ASSERT_EQ(agent1.lastExecutedAction, AgentAction::Wait);
}

