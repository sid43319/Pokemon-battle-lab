#include <api/serialization.hpp>


nlohmann::json moveToJson(const Move& move) {
    nlohmann::json result;
    result["name"] = move.name;
    result["power"] = move.power;
    result["accuracy"] = move.accuracy;
    result["category"] = categoryToString(move.category);
    result["priority"] = move.priority;
    result["type"] = typeToString(move.type);
    return result;
}

std::string typeToString(Type type) {
    switch(type) {
        case Type::Fire:
            return "Fire";
        case Type::Grass:
            return "Grass";
        case Type::Normal:
            return "Normal";
        case Type::Water:
            return "Water";
    }
    return "Unknown";

}

std::string categoryToString(MoveCategory category) {
    switch(category) {
        case MoveCategory::Physical:
            return "Physical";
        case MoveCategory::Special:
            return "Special";
    }
    return "Unknown";
}

nlohmann::json pokemonToJson(const Pokemon& pokemon) {
    nlohmann::json result;
    result["name"] = pokemon.name;
    result["type"] = typeToString(pokemon.type);
    result["currentHp"] = pokemon.currentHp;
    result["maxHp"] = pokemon.maxHp;
    result["isFainted"] = pokemon.isFainted();
    result["moves"] = nlohmann::json::array();
    for (Move m: pokemon.moves) {
        result["moves"].push_back(moveToJson(m));
    }
    return result;
}

nlohmann::json battleToJson(const BattleState& battle) {
    nlohmann::json result;
    result["turnNumber"] = battle.turnNumber;
    result["isOver"] = battle.isOver();
    result["first"] = pokemonToJson(battle.first);
    result["second"] = pokemonToJson(battle.second);
    return result;
}

std::string turnStatusToString(TurnStatus status) {
    switch(status) {
        case TurnStatus::BattleOver:
            return "BattleOver";
        case TurnStatus::InvalidFirstAction:
            return "InvalidFirstAction";
        case TurnStatus::InvalidSecondAction:
            return "InvalidSecondAction";
        case TurnStatus::Resolved:
            return "Resolved";
    }
    return "Unknown";
}

nlohmann::json attackResultToJson(const AttackResult& attack) {
    nlohmann::json result;
    result["attackerName"] = attack.attackerName;
    result["moveName"] = attack.moveName;
    result["damage"] = attack.damage;
    result["hit"] = attack.hit;
    return result;
}

nlohmann::json turnResultToJson(const TurnResult& result) {
    nlohmann::json rtn;
    rtn["status"] = turnStatusToString(result.status);
    rtn["attacks"] = nlohmann::json::array();
    for (AttackResult a: result.attacks) {
        rtn["attacks"].push_back(attackResultToJson(a));
    }
    return rtn;

}