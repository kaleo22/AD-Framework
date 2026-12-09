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

    CellState getCell(int x, int y)
    {
        return engine.map_.getCell(x, y);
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

