#include "engine/battle_factory.hpp"

BattleState createDemoBattle() {
    Pokemon charmander;
    charmander.type = Type::Fire;
    charmander.attack = 20;
    charmander.currentHp = 50;
    charmander.defense = 20;
    charmander.specialAttack = 25;
    charmander.specialDefense = 30;
    charmander.maxHp = 50;
    charmander.moves = {{"Flamethrower", 30, 100, MoveCategory::Special, 0, Type::Fire}, {"Scratch", 20, 100, MoveCategory::Physical}};
    charmander.name = "Charmander";
    charmander.speed = 30;

    Pokemon squirtle;
    squirtle.type = Type::Water;
    squirtle.attack = 25;
    squirtle.currentHp = 50;
    squirtle.defense = 15;
    squirtle.specialAttack = 30;
    squirtle.specialDefense = 30;
    squirtle.maxHp = 50;
    squirtle.moves = {{"Water Gun", 35, 95, MoveCategory::Special, 0, Type::Water}, {"Tackle", 20}, {"Quick Strike", 15, 100, MoveCategory::Physical, 1}};
    squirtle.name = "Squirtle";
    squirtle.speed = 20;


    BattleState battle{charmander, squirtle};
    return battle;
}