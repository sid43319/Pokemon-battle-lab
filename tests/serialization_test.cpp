#include <gtest/gtest.h>
#include "api/serialization.hpp"

TEST(Serialization, MoveUsesReadableEnumsAndNumericFields) {
    const Move move{"Flamethrower", 30, 95, MoveCategory::Special, 1, Type::Fire};
    const nlohmann::json expected = {
        {"name", "Flamethrower"}, {"power", 30}, {"accuracy", 95},
        {"category", "Special"}, {"priority", 1}, {"type", "Fire"}
    };
    EXPECT_EQ(moveToJson(move), expected);

    const auto physical = moveToJson(Move{"Tackle", 20});
    EXPECT_EQ(physical.at("category"), "Physical");
    EXPECT_EQ(physical.at("type"), "Normal");
    EXPECT_TRUE(physical.at("power").is_number_integer());
}

TEST(Serialization, BattleContainsDisplayStateAndMoveArraysWithoutRng) {
    Pokemon first;
    first.name = "Charmander";
    first.type = Type::Fire;
    first.maxHp = 50;
    first.currentHp = 25;
    first.moves = {{"Flamethrower", 30, 100, MoveCategory::Special, 0, Type::Fire}};
    Pokemon second;
    second.name = "Squirtle";
    second.type = Type::Water;
    second.maxHp = 60;
    second.currentHp = 0;
    const BattleState battle{first, second, 3};

    const auto result = battleToJson(battle);
    EXPECT_EQ(result.at("turnNumber"), 3);
    EXPECT_EQ(result.at("isOver"), true);
    EXPECT_TRUE(result.at("isOver").is_boolean());
    EXPECT_EQ(result.at("first").at("name"), "Charmander");
    EXPECT_EQ(result.at("first").at("type"), "Fire");
    EXPECT_EQ(result.at("first").at("currentHp"), 25);
    EXPECT_EQ(result.at("first").at("maxHp"), 50);
    EXPECT_EQ(result.at("first").at("isFainted"), false);
    const auto& moves = result.at("first").at("moves");
    ASSERT_TRUE(moves.is_array());
    ASSERT_EQ(moves.size(), 1u);
    EXPECT_EQ(moves[0].at("name"), "Flamethrower");
    EXPECT_EQ(result.at("second").at("name"), "Squirtle");
    EXPECT_EQ(result.at("second").at("type"), "Water");
    EXPECT_EQ(result.at("second").at("isFainted"), true);
    EXPECT_TRUE(result.at("second").at("moves").is_array());
    EXPECT_TRUE(result.at("second").at("moves").empty());
    EXPECT_FALSE(result.contains("rng"));
    // Public snapshots contain only these four top-level fields.
    EXPECT_EQ(result.size(), 4u);
}

TEST(Serialization, RejectedTurnsHaveReadableStatusAndEmptyAttackArray) {
    const TurnStatus statuses[] = {
        TurnStatus::BattleOver,
        TurnStatus::InvalidFirstAction,
        TurnStatus::InvalidSecondAction
    };
    const char* names[] = {"BattleOver", "InvalidFirstAction", "InvalidSecondAction"};
    for (int i = 0; i < 3; ++i) {
        const auto result = turnResultToJson(TurnResult{statuses[i], {}});
        EXPECT_EQ(result.at("status"), names[i]);
        EXPECT_TRUE(result.at("attacks").is_array());
        EXPECT_TRUE(result.at("attacks").empty());
    }
}

TEST(Serialization, ResolvedTurnPreservesAttackOrderAndMisses) {
    const TurnResult turn{TurnStatus::Resolved, {
        {"Charmander", "Flamethrower", 0, false},
        {"Squirtle", "Tackle", 20, true}
    }};
    const auto result = turnResultToJson(turn);
    EXPECT_EQ(result.at("status"), "Resolved");
    const auto& attacks = result.at("attacks");
    ASSERT_EQ(attacks.size(), 2u);
    EXPECT_EQ(attacks[0].at("attackerName"), "Charmander");
    EXPECT_EQ(attacks[0].at("moveName"), "Flamethrower");
    EXPECT_EQ(attacks[0].at("damage"), 0);
    EXPECT_EQ(attacks[0].at("hit"), false);
    EXPECT_EQ(attacks[1].at("attackerName"), "Squirtle");
    EXPECT_EQ(attacks[1].at("moveName"), "Tackle");
    EXPECT_EQ(attacks[1].at("damage"), 20);
    EXPECT_EQ(attacks[1].at("hit"), true);
    EXPECT_TRUE(attacks[1].at("hit").is_boolean());
}

