#include <httplib.h>
#include <nlohmann/json.hpp>
#include <unordered_map>
#include <mutex>
#include <iostream>
#include "engine/battle_factory.hpp"
#include "api/serialization.hpp"
#include <stdexcept>
#include <string>
#include <cstdint>
#include <limits>


int main() {
    httplib::Server server;

    std::unordered_map<int, BattleState> battles;
    std::mutex battlesMutex;
    int nextBattleId = 1;


    server.Get("/health",
        [](const httplib::Request&, httplib::Response& response) {
            nlohmann::json body;
            body["status"] = "ok";
            response.set_content(body.dump(), "application/json");
        });

    server.Get(R"(/battles/([0-9]+))",
    [&](const httplib::Request& request, httplib::Response& response) {
        int battleId;

        //converts str captured from request to int
        try {
            battleId = std::stoi(request.matches[1].str());
        } catch (const std::out_of_range&) {
            nlohmann::json body;
            body["error"] = "Battle ID is too large";

            response.status = 400;
            response.set_content(body.dump(), "application/json");
            return;
        }
        //mutex provides guard when looking up id
        std::lock_guard<std::mutex> lock(battlesMutex);

        //looks up battle at id
        auto found = battles.find(battleId);

        //battle doesnt exist (not found)
        if (found == battles.end()) {
            nlohmann::json body;
            body["error"] = "Battle not found";

            response.status = 404;
            response.set_content(body.dump(), "application/json");
            return;
        }

        nlohmann::json body;
        body["battleId"] = battleId;
        body["battle"] = battleToJson(found->second); //found->second grabs map's BattleState

        response.status = 200;
        response.set_content(body.dump(), "application/json");
        

    });

    std::cout << "Listening on http://127.0.0.1:8080\n";

    //creates new battle from post request
    server.Post("/battles",
    [&](const httplib::Request&, httplib::Response& response) {
        std::lock_guard<std::mutex> lock(battlesMutex);
        int battleId = nextBattleId++;
        battles.emplace(battleId, createDemoBattle());

        nlohmann::json body;
        body["battleId"] = battleId;
        body["battle"] = battleToJson(battles.at(battleId));

        response.status = 201;
        response.set_content(body.dump(), "application/json");
    });

    server.Post(R"(/battles/([0-9]+)/turns)",
    [&](const httplib::Request& request, httplib::Response& response) {
        int battleId;

        //converts str captured from request to int
        try {
            battleId = std::stoi(request.matches[1].str());
        } catch (const std::out_of_range&) {
            nlohmann::json body;
            body["error"] = "Battle ID is too large";
            response.status = 400;
            response.set_content(body.dump(), "application/json");
            return;
        }

        auto input = nlohmann::json::parse(request.body, nullptr, false);
        if (input.is_discarded() || !input.is_object() ||
            !input.contains("moveIndex") || !input["moveIndex"].is_number_integer()) {
            nlohmann::json body;
            body["error"] = "Body must contain an integer moveIndex";
            response.status = 400;
            response.set_content(body.dump(), "application/json");
            return;
        }

        std::lock_guard<std::mutex> lock(battlesMutex);
        auto found = battles.find(battleId);

         if (found == battles.end()) {
            nlohmann::json body;
            body["error"] = "Battle not found";

            response.status = 404;
            response.set_content(body.dump(), "application/json");
            return;
        }

        BattleState& battle = found->second;

        if(battle.isOver()) {
            nlohmann::json body;
            response.status = 409;
            body["error"] = "Battle is already over";
            response.set_content(body.dump(), "application/json");
            return;
        }

        const auto& index = input["moveIndex"];
        std::uint64_t moveIndex;

        if (index.is_number_unsigned()) {
            moveIndex = index.get<std::uint64_t>();
        } else {
            const auto signedIndex = index.get<std::int64_t>();
            if (signedIndex < 0) {
                nlohmann::json body;
                response.status = 400;
                body["error"] = "Move index is out of range";
                response.set_content(body.dump(), "application/json");
                return;
            }
            moveIndex = static_cast<std::uint64_t>(signedIndex);
        }

        if (moveIndex >= battle.first.moves.size() || moveIndex > static_cast<std::uint64_t>(std::numeric_limits<int>::max())) {
            nlohmann::json body;
            response.status = 400;
            body["error"] = "Move index is out of range";
            response.set_content(body.dump(), "application/json");
            return;
        }
        
        Action player{static_cast<int>(moveIndex)};
        
        if (battle.second.moves.empty()) {
            nlohmann::json body;
            response.status = 500;
            body["error"] = "Opponent has no moves";
            response.set_content(body.dump(), "application/json");
            return;
        }

        Action opponent{chooseRandomMove(battle.second, battle.rng)};

        TurnResult result = resolveTurn(battle, player, opponent);

        nlohmann::json body;
        response.status = 200;
        body["battleId"] = battleId;
        body["battle"] = battleToJson(battle);
        body["turn"] = turnResultToJson(result);

        response.set_content(body.dump(), "application/json");
        




    });

    if (!server.listen("127.0.0.1", 8080)) {
        std::cerr << "Failed to start server\n";
        return 1;
    }
}
