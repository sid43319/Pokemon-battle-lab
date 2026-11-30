#include <gtest/gtest.h>
#include "engine/pokemon.hpp"
#include "engine/battle.hpp"
#include <random>

TEST(Battle, ValidActionsResolveTurnAndAdvanceCounter) {
    Pokemon first;
    first.type = Type::Fire;
    first.maxHp = first.currentHp = 100;
    first.attack = first.defense = 20;
    first.speed = 30;
    first.moves = {{"Tackle", 20}, {"Heavy Hit", 30}};
    Pokemon second = first;
    second.speed = 20;
    BattleState battle{first, second};

    const auto results = resolveTurn(battle, Action{0}, Action{0});

    EXPECT_EQ(results.status, TurnStatus::Resolved);
    ASSERT_EQ(results.attacks.size(), 2u);
    EXPECT_EQ(battle.first.currentHp, 80);
    EXPECT_EQ(battle.second.currentHp, 80);
    EXPECT_EQ(battle.turnNumber, 2);

    // Index 1 must select the second move rather than always using index 0.
    const auto nextResults = resolveTurn(battle, Action{1}, Action{0});
    EXPECT_EQ(nextResults.status, TurnStatus::Resolved);
    ASSERT_EQ(nextResults.attacks.size(), 2u);
    EXPECT_EQ(nextResults.attacks[0].moveName, "Heavy Hit");
    EXPECT_EQ(battle.first.currentHp, 60);
    EXPECT_EQ(battle.second.currentHp, 50);
    EXPECT_EQ(battle.turnNumber, 3);
}

TEST(Battle, InvalidActionsLeaveHealthTurnAndRandomnessUnchanged) {
    Pokemon pokemon;
    pokemon.type = Type::Fire;
    pokemon.maxHp = pokemon.currentHp = 100;
    pokemon.attack = pokemon.defense = 20;
    pokemon.speed = 30;
    pokemon.moves = {{"Tackle", 20}};
    const BattleState initial{pokemon, pokemon};
    const Action choices[][2] = {
        {Action{0}, Action{1}},
        {Action{-1}, Action{0}},
        {Action{1}, Action{0}},
        {Action{0}, Action{-1}}
    };

    for (const auto& actions : choices) {
        BattleState battle = initial;
        const auto results = resolveTurn(battle, actions[0], actions[1]);

        const auto expectedStatus = actions[0].moveIndex == 0
            ? TurnStatus::InvalidSecondAction : TurnStatus::InvalidFirstAction;
        EXPECT_EQ(results.status, expectedStatus);
        EXPECT_TRUE(results.attacks.empty());
        EXPECT_EQ(battle.first.currentHp, initial.first.currentHp);
        EXPECT_EQ(battle.second.currentHp, initial.second.currentHp);
        EXPECT_EQ(battle.turnNumber, initial.turnNumber);
        EXPECT_TRUE(battle.rng == initial.rng);
    }
}

TEST(Battle, KnockoutResolvesNormallyAndFurtherTurnsAreRejected) {
    Pokemon first;
    first.type = Type::Fire;
    first.maxHp = first.currentHp = 50;
    first.attack = first.defense = 20;
    first.speed = 30;
    first.moves = {{"Tackle", 70}};
    Pokemon second = first;
    second.speed = 20;
    BattleState battle{first, second};

    const auto knockout = resolveTurn(battle, Action{0}, Action{0});
    EXPECT_EQ(knockout.status, TurnStatus::Resolved);
    ASSERT_EQ(knockout.attacks.size(), 1u);
    EXPECT_EQ(knockout.attacks[0].damage, 50);
    EXPECT_TRUE(battle.isOver());
    EXPECT_EQ(battle.turnNumber, 2);

    const auto savedRng = battle.rng;
    const auto afterBattle = resolveTurn(battle, Action{0}, Action{0});
    EXPECT_EQ(afterBattle.status, TurnStatus::BattleOver);
    EXPECT_TRUE(afterBattle.attacks.empty());
    EXPECT_EQ(battle.first.currentHp, 50);
    EXPECT_EQ(battle.second.currentHp, 0);
    EXPECT_EQ(battle.turnNumber, 2);
    EXPECT_TRUE(battle.rng == savedRng);
}

// This checks the test setup; battle-rule tests will come later.
TEST(Battle, TypeEffectivenessMatchesSupportedMatchups) {
    const Type types[] = {Type::Normal, Type::Fire, Type::Water, Type::Grass};
    const double expected[4][4] = {
        {1.0, 1.0, 1.0, 1.0},
        {1.0, 0.5, 0.5, 2.0},
        {1.0, 2.0, 0.5, 0.5},
        {1.0, 0.5, 2.0, 0.5}
    };
    for (int move = 0; move < 4; ++move) {
        for (int defender = 0; defender < 4; ++defender) {
            EXPECT_DOUBLE_EQ(typeEffectiveness(types[move], types[defender]),
                             expected[move][defender])
                << "Move row " << move << ", defender column " << defender;
        }
    }
}

TEST(Battle, DamageCombinesEffectivenessAndSameTypeBonus) {
    Pokemon attacker;
    attacker.type = Type::Fire;
    attacker.attack = 20;
    Pokemon defender;
    defender.type = Type::Grass;
    defender.defense = 20;
    Move move{"Fire Move", 30, 100, MoveCategory::Physical, 0, Type::Fire};

    EXPECT_EQ(calculateDamage(attacker, defender, move), 90);
    defender.type = Type::Water;
    EXPECT_EQ(calculateDamage(attacker, defender, move), 22);
    attacker.type = Type::Normal;
    defender.type = Type::Grass;
    EXPECT_EQ(calculateDamage(attacker, defender, move), 60);

    // Normal moves also receive STAB from a Normal attacker.
    move.type = Type::Normal;
    EXPECT_EQ(calculateDamage(attacker, defender, move), 45);

    // Clamp only after the modifiers, preserving zero for non-damaging inputs.
    attacker.type = Type::Fire;
    attacker.attack = 1;
    move.type = Type::Fire;
    move.power = 1;
    defender.defense = 100;
    EXPECT_EQ(calculateDamage(attacker, defender, move), 1);
    move.power = 0;
    EXPECT_EQ(calculateDamage(attacker, defender, move), 0);
    move.power = 30;
    attacker.attack = 0;
    EXPECT_EQ(calculateDamage(attacker, defender, move), 0);
}

TEST(Setup, BasicAssertion) {
    EXPECT_EQ(2 + 2, 4);
}

TEST(Battle, SameSeedProducesSameMoveSequence) {
    Pokemon squirtle;
    squirtle.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    squirtle.moves = {{"Water Gun", 35}, {"Tackle", 20}, {"Bite", 25}};
    std::mt19937 firstRng{42};
    std::mt19937 secondRng{42};
    bool sawDifferentMove = false;
    int previousIndex = -1;

    for (int draw = 0; draw < 50; ++draw) {
        const int firstIndex = chooseRandomMove(squirtle, firstRng);
        const int secondIndex = chooseRandomMove(squirtle, secondRng);

        ASSERT_GE(firstIndex, 0);
        ASSERT_LT(firstIndex, static_cast<int>(squirtle.moves.size()));
        EXPECT_EQ(firstIndex, secondIndex) << "Draw " << draw;
        if (draw > 0 && firstIndex != previousIndex) {
            sawDifferentMove = true;
        }
        previousIndex = firstIndex;
    }

    // Catch implementations that always return one index or reseed on every call.
    EXPECT_TRUE(sawDifferentMove);
}

TEST(Battle, RandomMoveHandlesEmptyAndSingleMoveLists) {
    Pokemon squirtle;
    squirtle.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    std::mt19937 rng{42};
    EXPECT_EQ(chooseRandomMove(squirtle, rng), -1);

    squirtle.moves = {{"Water Gun", 35}};
    EXPECT_EQ(chooseRandomMove(squirtle, rng), 0);
}


TEST(Battle, GuaranteedAccuracyOutcomesDoNotConsumeRandomness) {
    Pokemon attacker;
    attacker.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    attacker.name = "Squirtle";
    attacker.currentHp = 50;
    attacker.attack = 20;
    Pokemon defender;
    defender.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    defender.currentHp = 50;
    defender.defense = 20;
    std::mt19937 rng{42};
    const auto initialRng = rng;

    for (int accuracy : {-10, 0}) {
        const Move move{"Water Gun", 30, accuracy};
        const auto result = performAttack(attacker, defender, move, rng);
        EXPECT_FALSE(result.hit);
        EXPECT_EQ(result.damage, 0);
        EXPECT_EQ(result.attackerName, "Squirtle");
        EXPECT_EQ(result.moveName, "Water Gun");
        EXPECT_EQ(defender.currentHp, 50);
        EXPECT_TRUE(rng == initialRng);
    }

    for (int accuracy : {100, 110}) {
        defender.currentHp = 50;
        const Move move{"Water Gun", 30, accuracy};
        const auto result = performAttack(attacker, defender, move, rng);
        EXPECT_TRUE(result.hit);
        EXPECT_EQ(result.damage, 30);
        EXPECT_EQ(defender.currentHp, 20);
        EXPECT_TRUE(rng == initialRng);
    }
}

TEST(Battle, PartialAccuracyIsRepeatableAndUsesTheRoll) {
    Pokemon attacker;
    attacker.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    attacker.currentHp = 50;
    attacker.attack = 20;
    Pokemon firstDefender;
    firstDefender.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    firstDefender.defense = 20;
    Pokemon secondDefender = firstDefender;
    const Move move{"Water Gun", 30, 50};
    std::mt19937 firstRng{42};
    std::mt19937 secondRng{42};
    std::mt19937 expectedRng{42};
    std::uniform_int_distribution<int> roll(1, 100);
    bool sawHit = false;
    bool sawMiss = false;

    for (int attempt = 0; attempt < 50; ++attempt) {
        firstDefender.currentHp = secondDefender.currentHp = 50;
        const bool expectedHit = roll(expectedRng) <= move.accuracy;
        const auto first = performAttack(attacker, firstDefender, move, firstRng);
        const auto second = performAttack(attacker, secondDefender, move, secondRng);
        EXPECT_EQ(first.hit, expectedHit);
        EXPECT_EQ(first.hit, second.hit);
        EXPECT_EQ(first.damage, expectedHit ? 30 : 0);
        EXPECT_EQ(first.damage, second.damage);
        EXPECT_EQ(firstDefender.currentHp, expectedHit ? 20 : 50);
        EXPECT_EQ(firstDefender.currentHp, secondDefender.currentHp);
        sawHit = sawHit || first.hit;
        sawMiss = sawMiss || !first.hit;
    }
    EXPECT_TRUE(sawHit);
    EXPECT_TRUE(sawMiss);
}

TEST(Battle, MissStillAllowsOpponentToAttack) {
    Pokemon first;
    first.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    first.currentHp = 50;
    first.attack = first.defense = 20;
    first.speed = 30;
    Pokemon second = first;
    second.speed = 20;
    const Move miss{"Miss", 100, 0};
    const Move hit{"Tackle", 20, 100};
    std::mt19937 rng{42};

    const auto results = performTurn(first, second, miss, hit, rng);
    ASSERT_EQ(results.size(), 2u);
    EXPECT_FALSE(results[0].hit);
    EXPECT_EQ(results[0].damage, 0);
    EXPECT_TRUE(results[1].hit);
    EXPECT_EQ(first.currentHp, 30);
    EXPECT_EQ(second.currentHp, 50);
}

TEST(Pokemon, StoresHealth) {
    Pokemon pikachu;
    pikachu.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    pikachu.maxHp = 100;
    pikachu.currentHp = 65;

    EXPECT_EQ(pikachu.maxHp, 100);
    EXPECT_EQ(pikachu.currentHp, 65);
}

TEST(Pokemon, TakingDamageReducesHealth) {
    Pokemon pikachu;
    pikachu.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    pikachu.maxHp = 100;
    pikachu.currentHp = 65;

    pikachu.takeDamage(20);

    EXPECT_EQ(pikachu.currentHp, 45);
    EXPECT_EQ(pikachu.maxHp, 100);
}

TEST(Pokemon, TakingNegativeDamageDoesNothing) {
    Pokemon pikachu;
    pikachu.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    pikachu.maxHp = 100;
    pikachu.currentHp = 65;

    pikachu.takeDamage(-20);

    EXPECT_EQ(pikachu.currentHp, 65);
    EXPECT_EQ(pikachu.maxHp, 100);
}

TEST(Pokemon, TakingDamageGreaterThanCurrHpEqualsZero) {
    Pokemon pikachu;
    pikachu.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    pikachu.maxHp = 100;
    pikachu.currentHp = 65;

    pikachu.takeDamage(120);

    EXPECT_EQ(pikachu.currentHp, 0);
    EXPECT_EQ(pikachu.maxHp, 100);
}

TEST(Pokemon, PokemonFainted) {
    Pokemon pikachu;
    pikachu.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    pikachu.maxHp = 100;
    pikachu.currentHp = 0;

    EXPECT_TRUE(pikachu.isFainted());
}

TEST(Pokemon, PokemonNotFainted) {
    Pokemon pikachu;
    pikachu.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    pikachu.maxHp = 100;
    pikachu.currentHp = 1;

    EXPECT_FALSE(pikachu.isFainted());
}

TEST(Pokemon, TakingAttackReducesDefenderHp) {
    Pokemon pikachu;
    pikachu.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    pikachu.maxHp = 100;
    pikachu.currentHp = 65;
    pikachu.attack = 20;
    pikachu.defense = 20;
    Pokemon squirtle;
    squirtle.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    squirtle.maxHp = 60;
    squirtle.currentHp = 50;
    squirtle.moves = {{"Water Gun", 35}};
    squirtle.attack = 20;
    squirtle.defense = 20;

    std::mt19937 rng{42};
    performAttack(squirtle, pikachu, squirtle.moves[0], rng);

    EXPECT_EQ(pikachu.currentHp, 30);
    EXPECT_EQ(squirtle.currentHp, 50);
}

TEST(Pokemon, FaintedAttackerDoesNoDamage) {
    Pokemon pikachu;
    pikachu.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    pikachu.maxHp = 100;
    pikachu.currentHp = 65;
    pikachu.attack = 20;
    pikachu.defense = 20;
    Pokemon squirtle;
    squirtle.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    squirtle.maxHp = 60;
    squirtle.currentHp = 0;
    squirtle.moves = {{"Water Gun", 35}};
    squirtle.attack = 20;
    squirtle.defense = 20;

    std::mt19937 rng{42};
    performAttack(squirtle, pikachu, squirtle.moves[0], rng);

    EXPECT_EQ(pikachu.currentHp, 65);
    EXPECT_EQ(squirtle.currentHp, 0);
}

TEST(Pokemon, SpeedDeterminesOrder) {
    Pokemon pikachu;
    pikachu.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    pikachu.maxHp = 100;
    pikachu.currentHp = 65;
    pikachu.speed = 30;
    pikachu.moves = {{"Thunder Shock", 40}};
    pikachu.attack = 20;
    pikachu.defense = 20;
    Pokemon squirtle;
    squirtle.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    squirtle.maxHp = 60;
    squirtle.currentHp = 50;
    squirtle.moves = {{"Water Gun", 70}};
    squirtle.speed = 35;
    squirtle.attack = 20;
    squirtle.defense = 20;

    std::mt19937 rng{42};
    const auto results = performTurn(pikachu, squirtle, pikachu.moves[0], squirtle.moves[0], rng);

    EXPECT_EQ(pikachu.currentHp, 0);
    EXPECT_EQ(squirtle.currentHp, 50);
    ASSERT_EQ(results.size(), 1u);
    EXPECT_EQ(results[0].moveName, "Water Gun");
    EXPECT_EQ(results[0].damage, 65);
}


TEST(Pokemon, DiffSpeedsBothAttack) {
    Pokemon pikachu;
    pikachu.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    pikachu.maxHp = 100;
    pikachu.currentHp = 65;
    pikachu.speed = 30;
    pikachu.moves = {{"Thunder Shock", 40}};
    pikachu.attack = 20;
    pikachu.defense = 20;
    Pokemon squirtle;
    squirtle.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    squirtle.maxHp = 60;
    squirtle.currentHp = 50;
    squirtle.moves = {{"Water Gun", 30}};
    squirtle.speed = 35;
    squirtle.attack = 20;
    squirtle.defense = 20;

    std::mt19937 rng{42};
    const auto results = performTurn(pikachu, squirtle, pikachu.moves[0], squirtle.moves[0], rng);

    EXPECT_EQ(pikachu.currentHp, 35);
    EXPECT_EQ(squirtle.currentHp, 10);
    ASSERT_EQ(results.size(), 2u);
    EXPECT_EQ(results[0].moveName, "Water Gun");
    EXPECT_EQ(results[0].damage, 30);
    EXPECT_EQ(results[1].moveName, "Thunder Shock");
    EXPECT_EQ(results[1].damage, 40);
}

TEST(Battle, SpeedTieKnockoutPreventsCounterattack) {
    Pokemon first;
    first.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    first.maxHp = first.currentHp = 50;
    first.attack = first.defense = 20;
    first.speed = 30;
    first.moves = {{"Tackle", 50}};
    Pokemon second = first;

    // Repeat the same starting battle with matching seeds.
    Pokemon replayFirst = first;
    Pokemon replaySecond = second;
    std::mt19937 rng{42};
    std::mt19937 replayRng{42};

    performTurn(first, second, first.moves[0], second.moves[0], rng);
    performTurn(replayFirst, replaySecond,
                replayFirst.moves[0], replaySecond.moves[0], replayRng);

    // Exactly one faints; the winner takes no counterattack damage.
    EXPECT_NE(first.isFainted(), second.isFainted());
    EXPECT_EQ(first.currentHp + second.currentHp, 50);
    EXPECT_EQ(first.currentHp, replayFirst.currentHp);
    EXPECT_EQ(second.currentHp, replaySecond.currentHp);
}

TEST(Pokemon, AttackWithDefenseAndOffense) {
    Pokemon pikachu;
    pikachu.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    pikachu.moves = {{"Thunder Shock", 30}};
    pikachu.attack = 20;
    Pokemon squirtle;
    squirtle.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    squirtle.defense = 20;

    // Equal Attack and Defense leave damage equal to move power.
    EXPECT_EQ(calculateDamage(pikachu, squirtle, pikachu.moves[0]), 30);

    // Doubling Attack doubles damage.
    pikachu.attack = 40;
    EXPECT_EQ(calculateDamage(pikachu, squirtle, pikachu.moves[0]), 60);

    // Reset Attack, then double Defense to halve the original damage.
    pikachu.attack = 20;
    squirtle.defense = 40;
    EXPECT_EQ(calculateDamage(pikachu, squirtle, pikachu.moves[0]), 15);
}

TEST(Battle, HigherPriorityOverridesSpeedAndPreventsCounterattack) {
    Pokemon faster;
    faster.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    faster.name = "Charmander";
    faster.maxHp = faster.currentHp = 50;
    faster.attack = faster.defense = 20;
    faster.speed = 40;
    Pokemon slower = faster;
    slower.name = "Squirtle";
    slower.speed = 20;
    const Move normal{"Scratch", 50, 100, MoveCategory::Physical, 0};
    const Move priority{"Quick Strike", 70, 100, MoveCategory::Physical, 1};

    // Check priority works regardless of which argument holds the slower Pokemon.
    for (bool slowerIsFirst : {false, true}) {
        Pokemon fast = faster;
        Pokemon slow = slower;
        std::mt19937 rng{42};
        const auto initialRng = rng;
        const auto results = slowerIsFirst
            ? performTurn(slow, fast, priority, normal, rng)
            : performTurn(fast, slow, normal, priority, rng);

        EXPECT_TRUE(fast.isFainted());
        EXPECT_EQ(slow.currentHp, 50);
        ASSERT_EQ(results.size(), 1u);
        EXPECT_EQ(results[0].attackerName, "Squirtle");
        EXPECT_EQ(results[0].moveName, "Quick Strike");
        EXPECT_EQ(results[0].damage, 50);
        EXPECT_TRUE(results[0].hit);
        EXPECT_TRUE(rng == initialRng);
    }
}

TEST(Battle, MoveCategorySelectsPhysicalOrSpecialStats) {
    Pokemon attacker;
    attacker.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    attacker.attack = 20;
    attacker.specialAttack = 40;
    Pokemon defender;
    defender.type = Type::Fire; // Keep Normal test moves neutral and without STAB.
    defender.defense = 20;
    defender.specialDefense = 10;
    const Move physical{"Scratch", 30, 100, MoveCategory::Physical};
    const Move special{"Flamethrower", 30, 100, MoveCategory::Special};

    EXPECT_EQ(calculateDamage(attacker, defender, physical), 30);
    EXPECT_EQ(calculateDamage(attacker, defender, special), 120);

    // Physical stats must not affect a special move, or vice versa.
    attacker.attack = 0;
    defender.defense = 100;
    EXPECT_EQ(calculateDamage(attacker, defender, special), 120);
    attacker.attack = 20;
    defender.defense = 20;
    attacker.specialAttack = 0;
    defender.specialDefense = 100;
    EXPECT_EQ(calculateDamage(attacker, defender, physical), 30);
}

TEST(Battle, BattleReplayTest) {
    // Give both Pokemon enough health for randomness to matter across turns.
    Pokemon first;
    first.name = "Charmander";
    first.type = Type::Fire;
    first.maxHp = first.currentHp = 200;
    first.attack = first.defense = 20;
    first.specialAttack = first.specialDefense = 20;
    first.speed = 30;
    first.moves = {
        {"Scratch", 20},
        {"Flamethrower", 25, 70, MoveCategory::Special, 0, Type::Fire}
    };
    Pokemon second = first;
    second.name = "Squirtle";
    second.type = Type::Water;
    second.moves = {
        {"Tackle", 20},
        {"Water Gun", 15, 70, MoveCategory::Special, 0, Type::Water},
        {"Quick Strike", 10, 100, MoveCategory::Physical, 1}
    };

    BattleState battle1{first, second};
    BattleState battle2{first, second};
    battle1.rng.seed(42);
    battle2.rng.seed(42);
    int turnsPlayed = 0;

    // Alternate the player's moves; let each battle choose its own opponent move.
    for (int turn = 0; turn < 100 && !battle1.isOver(); ++turn) {
        SCOPED_TRACE(turn);
        ASSERT_FALSE(battle2.isOver());
        const Action player{turn % 2};
        const int opponent1 = chooseRandomMove(battle1.second, battle1.rng);
        const int opponent2 = chooseRandomMove(battle2.second, battle2.rng);
        ASSERT_EQ(opponent1, opponent2);

        const auto result1 = resolveTurn(battle1, player, Action{opponent1});
        const auto result2 = resolveTurn(battle2, player, Action{opponent2});
        ASSERT_EQ(result1.status, TurnStatus::Resolved);
        ASSERT_EQ(result2.status, result1.status);
        ASSERT_EQ(result1.attacks.size(), result2.attacks.size());
        for (std::size_t attack = 0; attack < result1.attacks.size(); ++attack) {
            const auto& a = result1.attacks[attack];
            const auto& b = result2.attacks[attack];
            EXPECT_EQ(a.attackerName, b.attackerName);
            EXPECT_EQ(a.moveName, b.moveName);
            EXPECT_EQ(a.damage, b.damage);
            EXPECT_EQ(a.hit, b.hit);
        }

        ++turnsPlayed;
        EXPECT_EQ(battle1.first.currentHp, battle2.first.currentHp);
        EXPECT_EQ(battle1.second.currentHp, battle2.second.currentHp);
        EXPECT_EQ(battle1.turnNumber, turnsPlayed + 1);
        EXPECT_EQ(battle1.turnNumber, battle2.turnNumber);
        EXPECT_TRUE(battle1.rng == battle2.rng);
        EXPECT_EQ(battle1.isOver(), battle2.isOver());
    }

    ASSERT_GT(turnsPlayed, 1);
    ASSERT_TRUE(battle1.isOver()) << "Battle did not finish within 100 turns";
    ASSERT_TRUE(battle2.isOver());
    EXPECT_NE(battle1.first.isFainted(), battle1.second.isFainted());
    EXPECT_EQ(battle1.first.isFainted(), battle2.first.isFainted());
    EXPECT_EQ(battle1.second.isFainted(), battle2.second.isFainted());
}

