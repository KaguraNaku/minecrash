#include <cstdint>
#include<array>
#include <stdint.h>
#include <stdexcept>
#include <cassert>
#include <random>
#include <bitset>
#include <algorithm>
#include <inplace_vector>
#include <utility>
// board: (row, col, mines) -> 依赖于：difficulty: enum
// matrix: -> board
enum class Difficulty: uint8_t{
    Easy,
    Normal,
    Hard,
    Custom,
    Count
};
struct Board{
    uint8_t rows;
    uint8_t cols;
    uint16_t mines;
}; 
struct Settings{
    struct Config{
        Difficulty difficulty: 3;  
        Board board;  
    };
    std::array<Config, static_cast<uint8_t>(Difficulty::Count)> configs{
        {
            {Difficulty::Easy, {9, 9, 10}},
            {Difficulty::Normal, {16, 16, 40}},
            {Difficulty::Hard, {16, 30, 99}},
            {Difficulty::Custom, {0, 0, 0}}
        }
    }; 
};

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


template<std::size_t N, std::size_t Bits>
class SuperBitSet{
    private:
        static_assert(Bits > 0 && Bits <= 64);
        std::bitset<N*Bits> data_;
    public:
        constexpr std::size_t size() const{
            return N;
        }
        uint64_t count (uint64_t value) const{
            uint64_t cnt = 0;
            for(std::size_t i=0; i < N; i++){
                if (test(i, value)) cnt++;
            }
            return cnt;
        }
        bool test(uint64_t idx, uint64_t value) const{
            return get(idx) == value; 
        }
        // 除2取余
        void set(uint64_t idx, uint64_t value){
            for(std::size_t i=0; i < Bits; i++){
                data_[idx*Bits+i] = (value >> i) &1;
            }
        }
        uint64_t get(uint64_t idx) const{
            uint64_t value = 0;
            for(std::size_t i = 0; i < Bits; i ++){
                value |= static_cast<uint64_t>(data_[idx*Bits+i]) << i;
            }
            return value;
        }
        void reset(){
            data_.reset();
        }
};

class Minesweeper{
    private:
        Difficulty difficulty_;
        Settings settings_;
        GameState gameState_;

        static constexpr uint8_t maxRows_ = 50;
        static constexpr uint8_t maxCols_ = 50;
        
        std::bitset<maxRows_*maxCols_> mines_;
        SuperBitSet<maxRows_*maxCols_, 2> cellStates_;

        using Transition = std::array<Cellstate, 4>;
        // Hidden Flagged Questioned Reveled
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

        const Board& getBoard() const{
            return settings_.configs[static_cast<std::size_t>(difficulty_)].board;
        }
        Board& getBoard(){
            return settings_.configs[static_cast<std::size_t>(difficulty_)].board;
        }

        std::pair<uint8_t, uint8_t> toCoordinate(uint16_t idx) const{
            const auto b = getBoard();
            const auto cols = b.cols;
            return {idx/cols, idx%cols};
        }
        uint16_t toIndex(uint8_t row, uint8_t col) const{
            const auto cols = getBoard().cols;
            return row*cols + col;
        }

        const auto& getTransition(Action act) const{
            assert(act != Action::Count && act != Action::MiddleClick);
            return transition_[static_cast<std::size_t>(act)];
        }  

        void placeMines(uint16_t cells, uint16_t mines){
            std::random_device rd;
            std::mt19937 gen(rd());
            std::uniform_int_distribution<uint16_t> dist(0, cells-1);
            while (mines_.count() < mines){
                this->mines_.set(dist(gen));
            }
        }
        void clearMines(){
            mines_.reset();
        }
        void setGameState(GameState state){
            gameState_ = state;
        }
        void chord(uint16_t idx){
            if(!isRevealed(idx)) return;
            const auto [cntMines, neighbors] = getNeighbors(idx);
            uint8_t cntFlags = 0;
            bool failure = false;
            for(auto neighbor : neighbors){
                if(isFlagged(neighbor)){
                    cntFlags++;
                    if(!isMine(neighbor)) failure = true;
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
            if(isRevealed(idx) || isFlagged(idx)) return;
            cellStates_.set(idx, static_cast<uint8_t>(Cellstate::Revealed));
            const auto [cntMines, neighbors] = getNeighbors(idx);
            if (cntMines) return;
            for (auto neighbor: neighbors) {
                revealCell(neighbor);
            }
        }
    public:
        explicit Minesweeper(Difficulty d): difficulty_(d){
            assert(d != Difficulty::Count && d != Difficulty::Custom);
            setGameState(GameState::Ready);
        }
        Minesweeper(Difficulty d, uint8_t r, uint8_t c, uint16_t m): difficulty_(d){
            assert(d == Difficulty::Custom);
            // TODO: Need add rollback to 50 machanism in GUI
            assert(r < 51 && c < 51);
            if (r < 1 || c < 1 || m < 1) throw std::invalid_argument("Invalid custom parameters!");
            else if (static_cast<uint16_t>(r)*c < m + 10u) throw std::invalid_argument("Too many mines exist!");
            auto& b = getBoard();
            b.rows = r;
            b.cols = c;
            b.mines = m;
            setGameState(GameState::Ready);
        }
        void start(){
            const Board& b = getBoard();
            cellStates_.reset();
            clearMines();
            placeMines(b.rows*b.cols, b.mines);
            setGameState(GameState::Active);
        }
        GameState getGameState() const{
            return gameState_;
        }
        Cellstate currentCellState(uint16_t idx) const{
            return static_cast<Cellstate>(cellStates_.get(idx));
        }
        Cellstate nextCellState(uint16_t idx, Action act) const{
            auto& transition = getTransition(act);
            auto current = cellStates_.get(idx);
            Cellstate next = transition[current];
            return next;
        }
        void click(uint16_t idx, Action act){
            const auto& b = getBoard();
            assert(idx < b.rows*b.cols);
            assert(act != Action::Count);
            if (getGameState() !=GameState::Active) return;
            if (act == Action::MiddleClick) chord(idx);
            else{
                auto nextState = nextCellState(idx, act);
                if(nextState == Cellstate::Revealed){
                    if (isMine(idx)) {
                        setGameState(GameState::Lost);
                        return;
                    }
                    revealCell(idx);
                }else {
                    cellStates_.set(idx, static_cast<uint8_t>(nextState));
                }
            }
            if (isWon()) setGameState(GameState::Won);
        }

        std::pair<uint8_t,
         std::inplace_vector<uint16_t, 8>> getNeighbors(uint16_t idx) const{
            const Board& b = getBoard();
            auto maxRow = b.rows-1;
            auto maxCol = b.cols-1;
            const auto [row, col] = toCoordinate(idx);
            std::inplace_vector<uint16_t, 8> neighbors;
            uint8_t cntMines = 0;
            for(auto i = std::max(0, row-1); i <= std::min(maxRow, row+1); i++){
                for(auto j = std::max(0, col-1); j<= std::min(maxCol, col+1); j++){
                    if(i == row && j == col) continue;
                    auto neighbor_idx = toIndex(i, j);
                    neighbors.push_back(neighbor_idx);
                    if (isMine(neighbor_idx)) cntMines++;
                }
            }
            return {cntMines, neighbors};
        }
        bool isWon() const{
            const auto& b = getBoard();
            return (mines_.count() + 
                cellStates_.count(static_cast<uint8_t>(Cellstate::Revealed)))
                == b.cols*b.rows;
        }
        bool isMine(uint16_t idx) const{
            return mines_.test(idx);
        }
        bool isRevealed(uint16_t idx) const{
            return cellStates_.test(idx, static_cast<uint8_t>(Cellstate::Revealed));
        } 
        bool isFlagged(uint16_t idx) const{
            return cellStates_.test(idx, static_cast<uint8_t>(Cellstate::Flagged));
        }
        int16_t getMineCounter() const{
            const Board& b = getBoard();
            return b.mines - cellStates_.count(static_cast<uint8_t>(Cellstate::Flagged));
        }
};
// 00:hidden 01:revealed 10:flagged 11:question -> 2bit = 1state
// 2500cells -> 2500state -> 5000bit