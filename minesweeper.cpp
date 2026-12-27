#include <cstdint>
#include<array>
#include <stdint.h>
#include <stdexcept>
#include <cassert>
#include <random>
#include <algorithm>
#include <inplace_vector>
#include <utility>
#include "super_bitset.h"
#include <bit>

enum class Action : uint8_t {
    LeftClick,
    RightClick,
    MiddleClick,
    Count
};

enum class Cellstate: uint8_t{
    Hidden =0b00,
    Flagged =0b01,
    Questioned =0b10,
    Revealed =0b11,
    Count
};
enum class GameState: uint8_t{
    Ready,
    Active,
    Won,
    Lost,
    Count
};

class Board{
    private:
        uint8_t cntRows_;
        uint8_t cntCols_;
        uint16_t cntMines_;
        std::vector<bool> mines_;
        static constexpr auto bits_ = std::bit_width(static_cast<unsigned>(Cellstate::Count) - 1u);
        SuperBoolVector<bits_> cellStates_;
        
    public:
        explicit Board(uint8_t r, uint8_t c, uint16_t m): cntRows_(r), cntCols_(c),cntMines_(m), mines_(r*c, false), cellStates_(r*c){}
        uint8_t getRows() const{
            return cntRows_;
        }
        uint8_t getCols() const{
            return cntCols_;
        }
        uint16_t getMineCount() const{
            return std::ranges::count(mines_, true);
        }
        uint16_t getRevealedCount() const{
            return cellStates_.count(static_cast<uint8_t>(Cellstate::Revealed));
        }
        uint16_t getFlagCount() const{
            return cellStates_.count(static_cast<uint8_t>(Cellstate::Flagged));
        }
        int16_t getMineCounter() const{
            return getMineCount() - getFlagCount();
        }
        Cellstate getCellstate(uint16_t idx) const{
            return static_cast<Cellstate>(cellStates_.get(idx));
        }
        void setCellstate(uint16_t idx, Cellstate state){
            cellStates_.set(idx, static_cast<uint8_t>(state));
        }
        std::pair<uint8_t, uint8_t> toCoordinate(uint16_t idx) const{
            return {idx/cntCols_, idx%cntCols_};
        }
        uint16_t toIndex(uint8_t row, uint8_t col) const{
            return row*cntCols_ + col;
        }
        void placeMines(){
            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_int_distribution<uint16_t> dist(0, cntRows_*cntCols_-1);
            uint16_t placed = 0;
            while (placed < cntMines_){
                auto idx = dist(gen);
                if (!mines_[idx]){
                    mines_[idx] = true;
                    placed++;
                }
            }
        }
        void clearMines(){
            std::ranges::fill(mines_, false);
        }
        std::pair<uint8_t,
         std::inplace_vector<uint16_t, 8>> getNeighbors(uint16_t idx) const{
            const auto [row, col] = toCoordinate(idx);
            std::inplace_vector<uint16_t, 8> neighbors;
            uint8_t cntMines = 0;
            for(auto i = std::max(0, row-1); i <= std::min(cntRows_-1, row+1); i++){
                for(auto j = std::max(0, col-1); j<= std::min(cntCols_-1, col+1); j++){
                    if(i == row && j == col) continue;
                    auto neighbor_idx = toIndex(i, j);
                    neighbors.push_back(neighbor_idx);
                    if (isMine(neighbor_idx)) cntMines++;
                }
            }
            return {cntMines, neighbors};
        }
        void reset(){
            clearMines();
            cellStates_.reset();
        }
        bool isMine(uint16_t idx) const{
            return mines_[idx];
        }
        bool isRevealed(uint16_t idx) const{
            return cellStates_.test(idx, static_cast<uint8_t>(Cellstate::Revealed));
        } 
        bool isFlagged(uint16_t idx) const{
            return cellStates_.test(idx, static_cast<uint8_t>(Cellstate::Flagged));
        }
};


class Minesweeper{
    public:
        enum class Difficulty : uint8_t{
            Easy,
            Normal,
            Hard,
            Custom,
            Count
        };

    private:
        struct BoardConfig{
            uint8_t cntRows_;
            uint8_t cntCols_;
            uint16_t cntMines_;
        };

        static constexpr std::array<BoardConfig,
            static_cast<std::size_t>(Difficulty::Custom)> configs_{{
                {9, 9, 10},
                {16, 16, 40},
                {16, 30, 99}
        }};

        using Transition = std::array<Cellstate,
            static_cast<std::size_t>(Cellstate::Count)>;

        // Hidden Flagged Questioned Revealed
        static constexpr std::array<Transition, 2> transition_{
            Transition{
                Cellstate::Revealed,
                Cellstate::Flagged,
                Cellstate::Revealed,
                Cellstate::Revealed,
            },
            Transition{
                Cellstate::Flagged,
                Cellstate::Questioned,
                Cellstate::Hidden,
                Cellstate::Revealed,
            },
        };

        Difficulty difficulty_;
        Board board_;
        GameState gameState_;

        const auto& getTransition(Action act) const{
            assert(act != Action::Count && act != Action::MiddleClick);
            return transition_[static_cast<std::size_t>(act)];
        }

        void setGameState(GameState state){
            gameState_ = state;
        }

        Minesweeper(Difficulty d, const BoardConfig& config)
            : difficulty_(d),
              board_(config.cntRows_, config.cntCols_, config.cntMines_),
              gameState_(GameState::Ready)
        {}

        void chord(uint16_t idx){
            if(!board_.isRevealed(idx)) return;
            const auto [cntMines, neighbors] = board_.getNeighbors(idx);
            uint8_t cntFlags = 0;
            bool failure = false;
            for(auto neighbor : neighbors){
                if(board_.isFlagged(neighbor)){
                    cntFlags++;
                    if(!board_.isMine(neighbor)) failure = true;
                }
            }
            if(cntMines && cntMines == cntFlags){
                if(failure){
                    setGameState(GameState::Lost);
                    return;
                }
                for(auto neighbor : neighbors){
                    revealCell(neighbor);
                }
            }
        }
        void revealCell(uint16_t idx){
            if(board_.isRevealed(idx) || board_.isFlagged(idx)) return;
            board_.setCellstate(idx, Cellstate::Revealed);
            const auto [cntMines, neighbors] = board_.getNeighbors(idx);
            if (cntMines) return;
            for (auto neighbor: neighbors) {
                revealCell(neighbor);
            }
        }

    public:
        explicit Minesweeper(Difficulty d)
            : Minesweeper(d, configs_.at(static_cast<std::size_t>(d)))
        {}

        explicit Minesweeper(uint8_t r, uint8_t c, uint16_t m)
            : difficulty_(Difficulty::Custom),
            board_(r, c, m),
            gameState_(GameState::Ready)
        {}

        void start(){
            board_.reset();
            board_.placeMines();
            setGameState(GameState::Active);
        }
        GameState getGameState() const{
            return gameState_;
        }
        Cellstate currentCellState(uint16_t idx) const{
            return board_.getCellstate(idx);
        }
        Cellstate nextCellState(uint16_t idx, Action act) const{
            auto& transition = getTransition(act);
            auto current = currentCellState(idx);
            Cellstate next = transition[static_cast<uint8_t>(current)];
            return next;
        }
        void click(uint16_t idx, Action act){
            assert(idx < board_.getRows()*board_.getCols());
            assert(act != Action::Count);
            if (getGameState() !=GameState::Active) return;
            if (act == Action::MiddleClick)  chord(idx);
            else{
                auto nextState = nextCellState(idx, act);
                if(nextState == Cellstate::Revealed){
                    if (board_.isMine(idx)) {
                        setGameState(GameState::Lost);
                        return;
                    }
                    revealCell(idx);
                }else {
                    board_.setCellstate(idx, nextState);
                }
            }
            if (isWon()) setGameState(GameState::Won);
        }


        bool isWon() const{
            const auto& b = board_;
            return b.getMineCount() + b.getRevealedCount() == b.getRows()*b.getCols();
        }

};
// 00:hidden 01:revealed 10:flagged 11:question -> 2bit = 1state
// 2500cells -> 2500state -> 5000bit