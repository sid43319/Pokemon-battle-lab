#pragma once
#include <engine/move.hpp>
#include <engine/pokemon.hpp>
#include <nlohmann/json.hpp>
#include <engine/battle_state.hpp>
#include <engine/battle.hpp>

nlohmann::json moveToJson(const Move& move);
std::string typeToString(Type type);
std::string categoryToString(MoveCategory category);
nlohmann::json pokemonToJson(const Pokemon& pokemon);
nlohmann::json battleToJson(const BattleState& battle);
std::string turnStatusToString(TurnStatus status);
nlohmann::json attackResultToJson(const AttackResult& attack);
nlohmann::json turnResultToJson(const TurnResult& result);