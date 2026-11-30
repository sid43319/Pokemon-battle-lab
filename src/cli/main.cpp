#include <iostream>
#include <engine/pokemon.hpp>
#include <engine/battle.hpp>
#include <engine/battle_state.hpp>
#include <api/serialization.hpp>
#include <engine/battle_factory.hpp>
#include <limits>



int chooseMove(const Pokemon& pokemon) {
        int moveCount = 1;
        int moveNumber = 0;
        std::cout << "Choose a move:\n";
        for (const Move& move: pokemon.moves) {
            std::cout << moveCount << ". " << move.name << " (Power: " << move.power << ")\n";
            moveCount++;
        }

        if (pokemon.moves.empty()) {
            return -1;
        }

        while (true) {
            std::cout << "Enter move number: ";
            if (!(std::cin >> moveNumber)) {
                if (std::cin.eof()) {
                    return -1;
                }
                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Please enter a number.\n";
                continue;
            }

            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            if (moveNumber >= 1 &&
                moveNumber <= static_cast<int>(pokemon.moves.size())) {
                break;
            }
            std::cout << "That move number is out of range.\n";
        }
        return moveNumber - 1;
}


int main() {


    BattleState battle = createDemoBattle();
    std::cout << battleToJson(battle).dump(2) << '\n';


    while (!battle.isOver()) {
        std::cout << "Turn Count: " << battle.turnNumber << std::endl;

        //call chooseMove to allow user input to select the pokemon's moves
        int moveIndex = chooseMove(battle.first);
        if (moveIndex == -1) {
            return 0;
        }
        
        //attribute moveIndex to action type
        Action user{moveIndex};

        //randomly select opponent's move
        int opponentMoveIndex = chooseRandomMove(battle.second, battle.rng);
        if (opponentMoveIndex == -1) {
            return 0;
        }

        //attribute opponentMoveIndex to action type
        Action opponent{opponentMoveIndex};

        TurnResult result = resolveTurn(battle, user, opponent);
        nlohmann::json response;
        response["battle"] = battleToJson(battle);
        response["turn"] = turnResultToJson(result);
        std::cout << response.dump(2) << '\n';

        if(result.status != TurnStatus::Resolved) {
            std::cout << "Turn cannot be completed, invalid turn status. Terminating battle." << std::endl;
            return 0;
        }

        //print out relevant info related to attack during each turn
        for (AttackResult a: result.attacks) {
            if (a.hit == false) {
                std::cout << a.attackerName << " used " << a.moveName << ", but missed!" << std::endl;
            } else {
                std::cout << a.attackerName << " used " << a.moveName << ", dealing " << a.damage << " damage." << std::endl;
            }
        }

        std::cout << battle.first.name << ": " << battle.first.currentHp << "HP" << std::endl;
        std::cout << battle.second.name << ": " << battle.second.currentHp << "HP" << std::endl;

    }

    if (battle.first.isFainted()) {
        std::cout << battle.second.name << " is the winner!" << std::endl;
    } else if (battle.second.isFainted()) {
        std::cout << battle.first.name << " is the winner!" << std::endl;
    }

    return 0;
}
