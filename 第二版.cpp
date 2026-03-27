#include <iostream>
#include <cmath>
#include <fstream>
#include <chrono>
#include <string>
#include <vector>
#include <algorithm>
#include <windows.h>
#include <stdlib.h>
#include <sstream>
#include <cstdint>
#include <cstring>

#define SIZE 8
#define SetColor(a) SetConsoleTextAttribute(GetStdHandle(STD_OUTPUT_HANDLE), a);

using namespace std;

typedef unsigned long long u64;
random_device rd;
mt19937 gen(rd());

enum class Player {
    NONE, X, O, N
};

struct Move {
    pair<int, int> po0, po1, po2;
    Move(): po0({-1, -1}), po1({-1, -1}), po2({-1, -1}) {}
    
    Move(pair<int, int> p0, pair<int, int> p1, pair<int, int> p2): po0(p0), po1(p1), po2(p2) {}
    
    bool operator == (const Move &a) const {
        return (a.po0 == po0) && (a.po1 == po1) && (a.po2 == po2);
    }
    
    // 序列化方法
    string serialize() const {
        return to_string(po0.second) + " " + to_string(po0.first) + " " +
               to_string(po1.second) + " " + to_string(po1.first) + " " +
               to_string(po2.second) + " " + to_string(po2.first);
    }
    
    // 反序列化方法
    static Move deserialize(const string& str) {
        Move move;
        istringstream iss(str);
        int x0, y0, x1, y1, x2, y2;
        if (iss >> y0 >> x0 >> y1 >> x1 >> y2 >> x2) {
            move.po0 = {x0, y0};
            move.po1 = {x1, y1};
            move.po2 = {x2, y2};
        }
        return move;
    }
};

class Board {
	private:
    Player cell[SIZE][SIZE];
    Player currentPlayer;
    Player winner;
    bool gameover;
    int stx[8] = {1, 1, 0, -1, -1, -1, 0, 1};
    int sty[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    
    bool isLegalPoint(int x, int y) const {
        if (x < 0 || x >= SIZE || y < 0 || y >= SIZE) return false;
        if (cell[x][y] != Player::NONE) return false;
        return true;
    }
    
    vector<pair<int, int>> getLegalMove_P(pair<int, int> p, pair<int, int> notin = {-2, -2}) const { 
        vector<pair<int, int>> ans;
        for (int ii = 0; ii < 8; ii++) {
            int k = 0;
            while (++k) {
                int xx = p.first + k * stx[ii];
                int yy = p.second + k * sty[ii];
                if (!isLegalPoint(xx, yy) && !(notin.first == xx && notin.second == yy)) break;
                ans.push_back({xx, yy});
            }
        }
        return ans;
    }
    
    void checkBoard() {
        vector<Move> v = getLegalMoves();
        if (v.empty()) {
            gameover = true;
            winner = (currentPlayer == Player::X) ? Player::O : Player::X;
        }
    }
    
    public:
    Board(): currentPlayer(Player::X), winner(Player::NONE), gameover(0) {
        reset();
    }
    
    void reset() {
        for (int i = 0; i < SIZE; i++) {
            for (int j = 0; j < SIZE; j++) {
                cell[i][j] = Player::NONE;
            }
        }
        cell[0][2] = cell[2][0] = cell[0][5] = cell[2][7] = Player::X;
        cell[7][2] = cell[5][0] = cell[7][5] = cell[5][7] = Player::O;
        currentPlayer = Player::X;
        winner = Player::NONE;
        gameover = false;
    }
    
    Board(const Board& other) : currentPlayer(other.currentPlayer), 
                                winner(other.winner), 
                                gameover(other.gameover) {
        for (int i = 0; i < SIZE; i++) {
            for (int j = 0; j < SIZE; j++) {
                cell[i][j] = other.cell[i][j];
            }
        }
    }
    
    vector<Move> getLegalMoves() const {
        vector<Move> ans;
        for (int i = 0; i < SIZE; i++) {
            for (int j = 0; j < SIZE; j++) {
                if (cell[i][j] == currentPlayer) {
                    vector<pair<int, int>> first_move = getLegalMove_P({i, j});
                    for (const auto& fm : first_move) {
                        vector<pair<int, int>> second_move = getLegalMove_P(fm, {i, j});
                        for (const auto& sm : second_move) {
                            ans.push_back({{i, j}, fm, sm});
                        }
                    }
                }
            }
        }
        return ans;
    }
    
    void makeMoves(Move move) {
        cell[move.po1.first][move.po1.second] = cell[move.po0.first][move.po0.second];
        cell[move.po0.first][move.po0.second] = Player::NONE;
        cell[move.po2.first][move.po2.second] = Player::N;
        currentPlayer = (currentPlayer == Player::X) ? Player::O : Player::X;
        checkBoard();
    }
    
    Player getCell(int i, int j) const {return cell[i][j];}
	Player getCurrentPlayer() const {return currentPlayer;}
	Player getWinner() const {return winner;}
	bool getGameover() const {return gameover;}
	
	void setCell(int i, int j, Player p) {cell[i][j] = p;}
	void setCurrentPlayer(Player p) {currentPlayer = p;}
	void setWinner(Player p) {winner = p;}
	void setGameover(bool f) {gameover = f;}
};


// MCTS 

class MCTSNode{
	public:
		Board state;
		MCTSNode* parent;
		vector<MCTSNode*> children;
		vector<Move> untried_moves;
		Move lastmove;
		int visits;
		double wins;
		int turns = 1;
		MCTSNode(Board st, MCTSNode* pa = nullptr, Move move = Move()) : state(st), parent(pa), visits(0), wins(0) {
			lastmove = move;
			untried_moves = state.getLegalMoves();
			if (pa != nullptr) {
				turns = pa->turns + 1;
			}
		}
		
		MCTSNode(Board st, int turnID) : state(st), parent(nullptr), visits(0), wins(0) {
			lastmove = Move();
			untried_moves = state.getLegalMoves();
			turns = turnID;
		}
		
		bool isTerminal() {
			return state.getGameover();
		}
		
		bool isFullyExpand() {
			return untried_moves.empty();
		}
};

class AdvancedEvaluator {
private:
	const u64 West = 9187201950435737471ull, East = 18374403900871474942ull, South = 18446744073709551360ull, North = 72057594037927935ull;
	const u64 SE = South & East, SW = South & West, NE = North & East, NW = North & West;
    const int INF = 1000000;
    u64 p1 = 0, p2 = 0, empties = 0;
    u64 uq[40] = { 0ull }, uk[40] = { 0ull }, q1[40] = { 0ull }, q2[40] = { 0ull }, k1[40] = { 0ull }, k2[40] = { 0ull };
    u64 uq1[40] = { 0ull }, uq2[40] = { 0ull }, uk1[40] = { 0ull }, uk2[40] = { 0ull }; // uq1为q1累加，uq2为q2累加 
    int qcnt1 = 0, qcnt2 = 0, kcnt1 = 0, kcnt2 = 0;
    int mobValues[SIZE][SIZE];
    
    int lowestBit(u64 a) {
		return a == 0 ? 64 : __builtin_ctzll(a);
	}
	
	int popcnt(u64 a) {
		return __builtin_popcountll(a);
	}
    
public:
    AdvancedEvaluator(const Board& board) {
        for (int i = 0; i < 8; i++) {
        	for (int j = 0; j < 8; j++) {
        		if (board.getCell(i, j) == Player::NONE) empties += (1ull << (i * 8 + j));
        		else if (board.getCell(i, j) == board.getCurrentPlayer()) p2 += (1ull << (i * 8 + j));
        		else if (board.getCell(i, j) == ((board.getCurrentPlayer() == Player::X) ? Player::O : Player::X)) p1 += (1ull << (i * 8 + j));
			}
		}
    }
    
	u64 shiftMask(u64 a, int shift, u64 num, u64 direction, u64 can) {
		u64 result = a;
		for (int i = 0; i < 7; i++) {
			result |= (shift > 0 ? result << num : result >> num) & direction & can;
		}
		return result;
	}
	
	u64 applyShifts(u64 tmp, u64 mask, const int shiftDirections[], const u64 shiftAmounts[], const u64 directions[]) {
		u64 result = tmp;
		for (int i = 0; i < 8; i++) {
			result |= shiftMask(tmp, shiftDirections[i], shiftAmounts[i], directions[i], mask);
		}
		return result;
	}
	
	void queenBFS() {
		uq1[0] |= p1, uq2[0] |= p2;
		int shiftDirections[8] = {-1, 1, -1, 1, -1, 1, -1, 1}; // 左移还是右移 
		u64 shiftAmounts[8] = {1, 1, 8, 8, 9, 9, 7, 7}; // 如何移动 
		u64 directions[8] = {North, South, West, East, NW, NE, SW, SE}; // 掩码 
		do {
			qcnt1++;
			u64 tmp = uq1[qcnt1 - 1];
			uq1[qcnt1] = applyShifts(tmp, empties | p1, shiftDirections, shiftAmounts, directions); // 可以跨过自己的子力，没有影响 
		} while (uq1[qcnt1] != uq1[qcnt1 - 1]); 
		for (int i = qcnt1 - 1; i >= 1; i--) 
			q1[i] = uq1[i] ^ uq1[i - 1]; // 算出每次多出的 
		do {
			qcnt2++;
			u64 tmp = uq2[qcnt2 - 1];
			uq2[qcnt2] = applyShifts(tmp, empties | p2, shiftDirections, shiftAmounts, directions);
		} while (uq2[qcnt2] != uq2[qcnt2 - 1]);
		for (int i = qcnt2 - 1; i >= 1; i--)
			q2[i] = uq2[i] ^ uq2[i - 1];
	}
	
	u64 applyShiftK(u64 a) {
		return (a >> 1 & West) | (a << 1 & East) | (a >> 8 & North) | (a << 8 & South) | (a >> 9 & NW) | (a << 9 & SE) | (a >> 7 & NE) | (a << 7 & SW);
	}
	
	void kingBFS() {
		uk1[0] |= p1, uk2[0] |= p2;
		do {
			kcnt1++;
			u64 a = uk1[kcnt1 - 1];
			a |= applyShiftK(a);
			uk1[kcnt1] = a & (empties | p1);
		} while (uk1[kcnt1] != uk1[kcnt1 - 1]);
		for (int i = kcnt1 - 1; i >= 1; i--)
			k1[i] = uk1[i] ^ uk1[i - 1];
		do {
			kcnt2++;
			u64 a = uk2[kcnt2 - 1];
			a |= applyShiftK(a);
			uk2[kcnt2] = a & (empties | p2);
		} while (uk2[kcnt2] != uk2[kcnt2 - 1]);
		for (int i = kcnt2 - 1; i >= 1; i--)
			k2[i] = uk2[i] ^ uk2[i - 1];
	}
	
	double evaltq() {
		double tq = 0;
		for (int i = 1; i < qcnt1; i++) {
			tq += popcnt(~uq2[min(i, qcnt2)] & q1[i]);
		}
		for (int i = 1; i < qcnt2; i++) {
			tq -= popcnt(~uq1[min(i, qcnt1)] & q2[i]);
		}
		for (int i = 1; i < min(qcnt1, qcnt2); i++) {
			tq -= 0.2 * popcnt(q1[i] & q2[i]); // 同时到，视角必然后手 
		}
		return tq;
	}
	
	double evaltt() {
		double tt = 0;
		for (int i = 1; i < kcnt1; i++) {
			tt += i * popcnt(~uk2[kcnt2] & k1[i]);
		}
		for (int i = 1; i < kcnt2; i++) {
			tt -= 1.2 * i * popcnt(~uk1[kcnt1] & k2[i]);
		}
		return tt;
	}
	
	double evaltk() {
		double tk = 0;
		for (int i = 1; i < kcnt1; i++) {
			tk += popcnt(~uk2[min(i, kcnt2)] & k1[i]);
			tk += popcnt(~uk2[kcnt2] & k1[i]);
		}
		for (int i = 1; i < kcnt2; i++) {
			tk -= popcnt(~uk1[min(i, kcnt1)] & k2[i]);
			tk -= popcnt(~uk1[kcnt1] & k2[i]);
		}
		for (int i = 1; i < min(kcnt1, kcnt2); i++) {
			tk -= 0.2 * popcnt(k1[i] & k2[i]);
		}
		return tk;
	}
	
	double evalp1() {
		double p1 = 0;
		for (int i = 1; i < qcnt1; i++) {
			p1 += pow(2.0, -i) * popcnt(q1[i]);
		}
		for (int i = 1; i < qcnt2; i++) {
			p1 -= pow(2.0, -i) * popcnt(q2[i]);
		}
		p1 *= 2;
		return p1;
	}
	
	double evalp2() {
		double p2 = 0;
		u64 intersect = k1[kcnt1] & k2[kcnt2];
		p2 += popcnt(k1[kcnt1] & ~k2[kcnt2]) - popcnt(k2[kcnt2] & ~k1[kcnt1]);// k1走得到，k2走不到 
		for (int i = 1; i < min(min(qcnt1, qcnt2), 10); i++) {
			p2 += (popcnt(intersect & k2[i]) - popcnt(intersect & k1[i])) / 6.0; //k1 比k2先到 
		}
		return p2;
	}
    
    // 计算mobility值（灵活度）
    double evalMo() {
        double w1 = 0, w2 = 0.0001;
		for (u64 blank = empties; blank; blank &= blank - 1) {
			int bit = lowestBit(blank);
			u64 ubit = 1ull << bit;
			ubit |= applyShiftK(ubit);
			int cnt = popcnt(ubit & empties);
			int row = bit / 8, column = bit % 8;
			mobValues[row][column] = cnt - 1;
		}
		for (u64 piece = p1; piece; piece &= piece - 1) {
			int bit = lowestBit(piece), cnt = 0;
			u64 upiece = 1ull << bit;
			u64 a[40] = { 0ull };
			a[0] |= upiece;
			do {
				++cnt;
				u64 result = a[cnt - 1];
				result |= applyShiftK(result);
				a[cnt] = (result & empties) ^ upiece;
			} while (a[cnt] != a[cnt - 1]);
			for (int x = cnt - 1; x >= 1; --x)a[x] ^= a[x - 1];
			for (int i = 1; i < cnt; i++) {
				for (; a[i]; a[i] &= a[i] - 1) {
					int bit = lowestBit(a[i]);
					int row = bit / 8, column = bit % 8;
					w1 += mobValues[row][column] / i;
				}
			}
		}
		for (u64 piece = p2; piece; piece &= piece - 1) {
			int bit = lowestBit(piece), cnt = 0;
			u64 upiece = 1ull << bit;
			u64 a[40] = { 0ull };
			a[0] |= upiece;
			do {
				++cnt;
				u64 result = a[cnt - 1];
				result |= applyShiftK(result);
				a[cnt] = (result & empties) ^ upiece;
			} while (a[cnt] != a[cnt - 1]);
			for (int x = cnt - 1; x >= 1; x--)
				a[x] ^= a[x - 1];
			for (int i = 1; i < cnt; ++i) {
				for (; a[i]; a[i] &= a[i] - 1) {
					int bit = lowestBit(a[i]);
					int row = bit / 8, column = bit % 8;
					w2 += mobValues[row][column] / i;
				}
			}
		}
		return w1 / w2;
    }
    
    double evaluateBoard(int turnID) {
//    	board.print_board();
		queenBFS();
		kingBFS();
        double tq = evaltq();
        double tk = evaltk();
        double p1 = evalp1();
        double p2 = evalp2();
        double mo = evalMo();
        double tt = evaltt();
        
        double k1, k2, k3, k4, k5, k6;
        if (turnID <= 20) {
        	k1 = 0.2, k2 = 0.5, k3 = 0.1, k4 = 0.1, k5 = 0.4;
		}
        else {
        	k1 = 0.2, k2 = 0.5, k3 = 0.1, k4 = 0.1, k5 = 0.1;
		} 
        if (turnID <= 40 && turnID >= 10) {
        	k6 = 0.2;
		}
//		cout << k1 << " " << k2 << " " << k3 << " " << k4 << " " << k5 << endl;
		double sum_k = k1 + k2 + k3 + k4 + k5 + k6;
		k1 /= sum_k; k2 /= sum_k; k3 /= sum_k; k4 /= sum_k; k5 /= sum_k; k6 /= sum_k;
        
        // 计算总评估值
        double value = k1 * tq + k2 * tk + k3 * p1 + k4 * p2 + k5 * mo + k6 * tt;
        // 归一化到[0, 1]范围
        return (1 + tanh(value / 5.0)) / 2;
    }
};

class OptimizedMCTS{
	private:
		MCTSNode* root;
		double explorationParam = 1.414;
		int timeLimit;
		
		void run() { // 一开始我Botzone炸掉的原因就是忘重写新run()函数了。。。 
	        auto startTime = chrono::steady_clock::now();
	        auto timeLimitMs = chrono::milliseconds(timeLimit);
	        
	        int iterations = 0;
	        while (true) {
	            auto currentTime = chrono::steady_clock::now();
	            auto elapsed = chrono::duration_cast<chrono::milliseconds>(currentTime - startTime);
	            
	            if (elapsed >= timeLimitMs) {
	                break;
	            }
	            
	            MCTSNode* node = selectNode();
	            MCTSNode* child = expand(node);
	            double p = simulate(child);
	            backp(child, p);
	            iterations++;
	        }
	    }
	
		MCTSNode* selectBestChild(MCTSNode* node) {
			MCTSNode* bestChild = nullptr;
			double maxUCB = 0;
			for (auto& child : node->children) {
				if (child->visits == 0) {
					return child;
				}
				double winrate = child->wins / child->visits;
				double expl = explorationParam * sqrt(log(node->visits) / child->visits);
				double UCB = winrate + expl;
				if (UCB > maxUCB) {
					maxUCB = UCB;
					bestChild = child;
				}
			}
			return bestChild;
		}
		
		MCTSNode* selectNode() {
			MCTSNode* it = root;
			while (!it->isTerminal() && it->isFullyExpand()) {
				it = selectBestChild(it);
			}
			return it;
		}
		
		
		MCTSNode* expand(MCTSNode* node) {
	        if (!node->isTerminal() && !node->untried_moves.empty()) {
	            uniform_int_distribution<> dis(0, node->untried_moves.size() - 1);
	            int selectedIndex = dis(gen);
	            Move move = node->untried_moves[selectedIndex];
	            node->untried_moves.erase(node->untried_moves.begin() + selectedIndex);
	            
	            Board newState = node->state;
	            newState.makeMoves(move);
	            MCTSNode* child = new MCTSNode(newState, node, move);
	            node->children.push_back(child);
	            return child;
	        }
	        return node;
	    }
	    
	    double randsimulate(MCTSNode* node) {
			Board simstate = node->state;
			while (!simstate.getGameover()) {
				vector<Move> moves = simstate.getLegalMoves();
				uniform_int_distribution<> dis(0, moves.size() - 1);
				simstate.makeMoves(moves[dis(gen)]);
			}
			if (simstate.getWinner() == node->state.getCurrentPlayer()) return 0;
			else return 1;
		}
		
		double simulate(MCTSNode* node) {
	        if (node->turns >= 46) {
	            return randsimulate(node); // 大残局随机效率比评估函数要好 
	        }
	        AdvancedEvaluator evaluator = AdvancedEvaluator(node->state);
	        double winRate = evaluator.evaluateBoard(node->turns);
	        if (node->isTerminal()) {
	            return (node->state.getWinner() == node->state.getCurrentPlayer()) ? 0.0 : 1.0;
	        }
	        return winRate;
	    }
		
		void backp(MCTSNode* node, double p) {
			while (node != nullptr) {
				node->visits++;
				node->wins += p;
				node = node->parent;
				p = 1 - p;
			}
		}
		
		void deleteTree(MCTSNode* x, MCTSNode* notnode = nullptr) {
			for (auto child : x->children) {
				if (notnode == child) continue;
				deleteTree(child, notnode);
			}
			delete x;
		}
		
		
	public:
		OptimizedMCTS(Board& state, int it, int turns = 1) : timeLimit(it) {
			root = new MCTSNode(state, turns);
		}
		
		void update_root(Move move) { // 复用搜索树，为什么Botzone不行。。。 
		    MCTSNode* new_root = nullptr;
		    for (auto child : root->children) {
		        if (child->lastmove == move) {
		            new_root = child;
		            break;
		        }
		    }
		    if (new_root) {
		        new_root->parent = nullptr;
		        for (auto child : root->children) {
		            if (child != new_root) {
		                deleteTree(child);
		            }
		        }
		        delete root;
		        root = new_root;
		    }
			else {
		        Board newstate = root->state;
		        int newturnID = root->turns + 1;
		        newstate.makeMoves(move);
		        deleteTree(root);
		        root = new MCTSNode(newstate, newturnID);
		    }
		}
		
		Move makeBestMove() {
	    	Move bestmove;
	        if (root->turns == 1) {
	        	Sleep(1000);
	        	bestmove = Move({0, 2}, {6, 2}, {3, 5});
			}
			else {
				run();
		        double maxScore = -INFINITY;
		        
		        for (auto child : root->children) {
		            if (child->visits > 0) {
		                double score = child->wins / child->visits;
		                if (score > maxScore) {
		                    maxScore = score;
		                    bestmove = child->lastmove;
		                }
		            }
		        }
		        
		        if (maxScore == -INFINITY && !root->children.empty()) {
		            bestmove = root->children[0]->lastmove;
		        }
		    }
	        return bestmove;
    }
};

class GameState{
	private:
	Board board;
    Player humanPlayer;
    Player aiPlayer;
    int turnID;
    
    public:
    GameState() {
    	
	}
    	
    Board getBoard() const {return board;}
    Player getHumanPlayer() const {return humanPlayer;}
    Player getAIPlayer() const {return aiPlayer;}
    int getTurnID() const {return turnID;}
    Player getWinner() const {return board.getWinner();}
    bool getGameover() const {return board.getGameover();}
	Player getCurrentPlayer() const {return board.getCurrentPlayer();}
    void setBoard(const Board& b) {board = b;}
    void setTurnID(int t) {turnID = t;}
    void setHumanPlayer(Player p) {humanPlayer = p;}
    void setAIPlayer(Player p) {aiPlayer = p;}
    bool isHuman() const {return humanPlayer == board.getCurrentPlayer();}
	bool isAI() const {return aiPlayer == board.getCurrentPlayer();}
	
	void updateMove(Move move) {
		board.makeMoves(move);
		turnID++;
	}
};

class ColorBoardDisplay {
private:
    int boardDisplay[SIZE][SIZE];  // 0:X棋子, 1:O棋子, 2:障碍, 3:空位, 4:可选移动, 5:可选障碍
    int patt[SIZE][SIZE];
    char patt2[SIZE][SIZE];
    int n = 3, m = 5;
    int stx[8] = {1, 1, 0, -1, -1, -1, 0, 1};
    int sty[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    
    // 颜色定义
    int color[6] = {0xff, 0xff, 0xff, 0xff, 0xaa, 0xcc};  // 背景色
    int c[3] = {0x00, 0xf0, 0x99};  // 前景色
    int BColor = 0x0f;  // 边框颜色
    
    void printLine() {
        SetColor(BColor);
        for (int i = 0; i < SIZE; i++) {
            for (int j = 0; j <= m; j++)
				cout << ' ';
        }
        cout << ' ';
        SetColor(0x0f);
        cout << endl;
    }
    
    void mark(int x, int y, int flag) {
        for (int ii = 0; ii < 8; ii++) {
            int xx = x, yy = y;
            while (true) {
                xx += stx[ii];
                yy += sty[ii];
                if (xx < 0 || xx >= SIZE || yy < 0 || yy >= SIZE) break;
                if (boardDisplay[xx][yy] == 3) {
                    boardDisplay[xx][yy] = flag;  // 可移动位置
                }
                else break;
            }
        }
    }
    
    void clearAllHighlights() {
        for (int i = 0; i < SIZE; i++) {
            for (int j = 0; j < SIZE; j++) {
                if (boardDisplay[i][j] == 4 || boardDisplay[i][j] == 5) {
                    boardDisplay[i][j] = 3;
                }
            }
        }
    }
    
    public:
    ColorBoardDisplay() {
        for (int i = 0; i < SIZE; i++)
            for (int j = 0; j < SIZE; j++)
                boardDisplay[i][j] = 3;
        
        boardDisplay[0][2] = boardDisplay[2][0] = boardDisplay[0][5] = boardDisplay[2][7] = 0; // X
        boardDisplay[7][2] = boardDisplay[5][0] = boardDisplay[7][5] = boardDisplay[5][7] = 1; // O
        memset(patt, 0, sizeof(patt));
        memset(patt2, 0, sizeof(patt2));
        for (int i = 2; i <= n - 1; i++) {
            for (int j = 2; j <= m - 1; j++) {
                patt[i][j] = 1;
            }
            patt2[i][1] = patt2[i][m] = '|';
        }
        for (int j = 2; j <= m - 1; j++) {
            patt2[1][j] = patt2[n][j] = '-';
        }
    }

    // 从Board对象更新显示状态
    void updateFromBoard(const Board& board) {
        for (int i = 0; i < SIZE; i++) {
            for (int j = 0; j < SIZE; j++) {
                switch (board.getCell(i, j)) {
                    case Player::X: 
                        boardDisplay[i][j] = 0;
                        break;
                    case Player::O: 
                        boardDisplay[i][j] = 1;
                        break;
                    case Player::N: 
                        boardDisplay[i][j] = 2;
                        break;
                    case Player::NONE:
                        boardDisplay[i][j] = 3;
                        break;
                }
            }
        }
    }
    void printBoard() {
        SetColor(BColor);
        for (int i = 0; i < SIZE; i++) {
            for (int j = 0; j <= m; j++) {
            	if (j == (m + 1) / 2) cout << i;
				else cout << ' ';
			}
        }
        cout << ' ';
        SetColor(0x0f);
        cout << endl;
        for (int i = 0; i < SIZE; i++) {
            for (int j = 1; j <= n; j++) {
                SetColor(BColor);
                if (j == (n + 1) / 2) cout << i;
				else cout << ' ';
                for (int k = 0; k < SIZE; k++) {
                    int cellType = boardDisplay[i][k];
                        SetColor(color[cellType]);
                    for (int ii = 1; ii <= m; ii++) {
                        if ((cellType == 0 || cellType == 2) && patt[j][ii]) {
                            SetColor(c[cellType]);
                            cout << ' ';
                            SetColor(color[cellType]);
                        }
                        else if (cellType == 1 && patt2[j][ii]) {
                            SetColor(c[1]);
                            cout << patt2[j][ii];
                            SetColor(color[cellType]);
                        }
                        else cout << ' ';
                    }
                    SetColor(BColor);
                    cout << ' ';
                }
                SetColor(0x0f);
                cout << endl;
            }
            printLine();
        }
    }
    
    void showMoveOptions(pair<int, int> piece) {
    	system("cls");
        clearAllHighlights();
        mark(piece.first, piece.second, 4);
    }
    
    void showObstacleOptions(pair<int, int> from, pair<int, int> to) {
    	system("cls");
        clearAllHighlights();
        int player = boardDisplay[from.first][from.second];
        boardDisplay[from.first][from.second] = 3;
        mark(to.first, to.second, 5);
        boardDisplay[from.first][from.second] = 4;
        boardDisplay[to.first][to.second] = player;
    }
    
    void showLastOptions(Move move) {
    	system("cls");
        clearAllHighlights();
        int player = boardDisplay[move.po0.first][move.po0.second];
        boardDisplay[move.po0.first][move.po0.second] = 3;
        boardDisplay[move.po1.first][move.po1.second] = player;
        boardDisplay[move.po2.first][move.po2.second] = 2;
	}
    
    int getCell(int i, int j) {
    	return boardDisplay[i][j];
	}
};

class UIUtils {
	private:
		UIUtils() {}
	
	public:
	static ColorBoardDisplay UIBoard;
		
    static char Player2char(Player player) {
        switch (player) {
            case Player::X : return 'X';
            case Player::O : return 'O';
            case Player::NONE : return '.';
            default: return '#';
        }
    }
    
    static Player char2Player(char player) {
        switch (player) {
            case 'X' : return Player::X;
            case 'O' : return Player::O;
            case '.' : return Player::NONE;
            default: return Player::N;
        }
    }
    
    static void displayMenu() {
        system("cls");
        cout << "欢迎来到Amazons棋游戏!" << endl;
        cout << "这是一个玩家与AI对战的策略游戏。" << endl;
        cout << "\n========== 游戏菜单 ==========" << endl;
        cout << "1. 新游戏" << endl;
        cout << "2. 加载游戏" << endl;
        cout << "3. 加载复盘" << endl;
        cout << "4. 退出游戏" << endl;
        cout << "==============================" << endl;
        cout << "请选择 (1-4): ";
    }
    
    static void displayInGameMenu() {
    	system("cls"); 
        cout << "\n========== 游戏操作 ==========" << endl;
        cout << "1. 继续游戏" << endl;
        cout << "2. 保存游戏" << endl;
        cout << "3. 查看复盘" << endl;
        cout << "4. 返回主菜单" << endl;
        cout << "==============================" << endl;
        cout << "请选择 (1-4): ";
    }
    
    static int getMenuChoice(int m) {
        int choice;
        while (true) {
            if (cin >> choice) {
                if (choice >= 1 && choice <= m) {
                    return choice;
                }
            } else {
                cin.clear();
                cin.ignore(numeric_limits<streamsize>::max(), '\n');
            }
            cout << "无效选择，请重新输入 (1-" << m << "): ";
        }
    }

	static pair<int, int> inputPair() {
	    int first, second;
	    bool validInput = false;
	    
	    while (!validInput) {
	        if (cin >> first) {
	            if (cin >> second) {
	            	if (first == -1 && second == -1) {
	            		validInput = true;
					}
	            	else if (first < 0 || first >= SIZE || second < 0 || second >= SIZE) {
			        	cout << "非法位置，请重新输入！" << endl;
			        	cin.clear();
			        	cin.ignore(numeric_limits<streamsize>::max(), '\n');
					}
					else validInput = true;
	            } else {
	                cout << "输入格式错误！" << endl;
	                cin.clear();
	                cin.ignore(numeric_limits<streamsize>::max(), '\n');
	            }
	        } else {
	            cout << "输入格式错误！" << std::endl;
	            cin.clear();
	            cin.ignore(numeric_limits<streamsize>::max(), '\n');
	        }
	    }
	    
	    return std::make_pair(second, first);
	}
    
    static void output_move(const Move& move) {
        cout << "移动: (" << move.po0.second << "," 
             << move.po0.first << ") -> ("
             << move.po1.second << "," 
             << move.po1.first << ") 障碍: ("
             << move.po2.second << "," 
             << move.po2.first << ")" << endl;
    }
    
    static bool isValidFilename(const string& filename) {
	    if (filename.empty()) return false;
	    
	    const string illegalChars = "\\/:*?\"<>|.";
	    for (char c : filename) {
	        if (illegalChars.find(c) != string::npos) {
	            return false;
	        }
		}
	    // 检查特殊设备名（不区分大小写）
	    string upperFilename = filename;
	    transform(upperFilename.begin(), upperFilename.end(), 
	              upperFilename.begin(), ::toupper);
	    
	    const vector<string> reservedNames = {
	        "CON", "PRN", "AUX", "NUL",
	        "COM1", "COM2", "COM3", "COM4", "COM5", "COM6", "COM7", "COM8", "COM9",
	        "LPT1", "LPT2", "LPT3", "LPT4", "LPT5", "LPT6", "LPT7", "LPT8", "LPT9"
	    };
	    
	    // 提取基本文件名（去掉扩展名）
	    string basename = upperFilename;
	    size_t dotPos = basename.find_last_of('.');
	    if (dotPos != string::npos) {
	        basename = basename.substr(0, dotPos);
	    }
	    for (const string& reserved : reservedNames) {
	        if (basename == reserved) {
	            return false;
	        }
	    }
	    if (filename.length() > 100) {
	        return false;
	    }
	    return true;
	}
	
	static string inputFileName() {
		string filename;
		while (true) {
			cin >> filename;
			if (isValidFilename(filename)) break;
			else {
				cout << "文件名不合法，请重新输入" << endl; 
			}
		}
		return filename; 
	} 
    
    static string selectFileFromList(const vector<string>& files, const string& fileType = "存档") {
        if (files.empty()) {
            cout << "没有找到" << fileType << "文件。" << endl;
            return "";
        }
        cout << "\n========== 可用" << fileType << " ==========" << endl;
        for (size_t i = 0; i < files.size(); i++) {
            cout << i + 1 << ". " << files[i] << endl;
        }
        cout << "==============================" << endl;
        cout << "请选择 (1-" << files.size() << "): ";
        int choice;
        choice = getMenuChoice(files.size());
        return files[choice - 1];
    }
	
	static void showOverwriteMenu(const string& filename) {
	    cout << "\n文件 '" << filename << "' 已存在！" << endl;
	    cout << "请选择操作：" << endl;
	    cout << "1. 覆盖现有文件" << endl;
	    cout << "2. 创建新版本（自动添加序号）" << endl;
	    cout << "3. 输入新文件名" << endl;
	    cout << "4. 取消保存" << endl;
	    cout << "请选择 (1-4): ";
	}
	
	static void printBoard(GameState* state, bool f = 0) {
		string human = (state->getHumanPlayer() == Player::X ? "黑棋" : "白棋");
		string ai = (state->getAIPlayer() == Player::X ? "黑棋" : "白棋");
		cout << "\n=== 第 " << state->getTurnID() << " 回合 ===" << endl;
		if (state->isHuman() ^ f) {
			cout << endl << "--- 玩家回合 (" << human << ") ---" << endl;
		}
		else if (state->isAI() ^ f) {
			cout << endl << "--- AI回合 (" << ai << ") ---" << endl;
		}
		cout << endl;
		UIBoard.printBoard();
		SetColor(0x0f);
        cout << "\n图例: ";
        cout << human;
        cout << "=你, ";
        cout << ai;
        SetColor(0x0f);
        cout << "=AI, ";
        SetColor(0x99);
        cout << " ";
        SetColor(0x0f);
        cout << "=障碍, ";
        SetColor(0xaa);
        cout << " ";
        SetColor(0x0f);
        cout << "=可移动, ";
        SetColor(0xcc);
        cout << " ";
        SetColor(0x0f);
        cout << "=可放障碍" << endl;
	    string humanP = "玩家(";
	    humanP += human;
	    humanP.push_back(')');
	    string aiP = "AI(";
	    aiP += ai;
	    aiP.push_back(')');
	    cout << "===========================" << endl;
	}
	
	static void showMove(GameState* state, Move move) {
		system("cls");
		Board tmpb = state->getBoard();
		Player p = tmpb.getCell(move.po0.first, move.po0.second);
		tmpb.setCell(move.po0.first, move.po0.second, Player::NONE);
		tmpb.setCell(move.po1.first, move.po1.second, p);
		UIBoard.updateFromBoard(tmpb);
		printBoard(state);
		Sleep(1500);
		system("cls");
		tmpb.setCell(move.po2.first, move.po2.second, Player::N);
		UIBoard.updateFromBoard(tmpb);
		printBoard(state);
	}
};

ColorBoardDisplay UIUtils::UIBoard;
// 游戏存档版本控制
const int GAME_FILE_VERSION = 3;  // 版本3：最终版——代码结构化 

class FileGuard {
    ifstream& file;
	public:
	    FileGuard(ifstream& f) : file(f) {}
	    ~FileGuard() { if (file.is_open()) file.close(); }
};

class FileUtils{
	private:
		FileUtils() {}
		
	public:
	static uint32_t Calculate(const char* data, size_t length) {
        static uint32_t crcTable[256];
        static bool tableGenerated = false;
        
        if (!tableGenerated) {
            for (uint32_t i = 0; i < 256; i++) {
                uint32_t c = i;
                for (int j = 0; j < 8; j++) {
                    c = (c & 1) ? (0xEDB88320 ^ (c >> 1)) : (c >> 1);
                }
                crcTable[i] = c;
            }
            tableGenerated = true;
        }
        
        uint32_t crc = 0xFFFFFFFF;
        for (size_t i = 0; i < length; i++) {
            crc = crcTable[(crc ^ data[i]) & 0xFF] ^ (crc >> 8);
        }
        return crc ^ 0xFFFFFFFF;
    }
	
	// 增强的calculateChecksum函数
	static uint32_t calculateSaveChecksum(const Board& board, 
	                              Player humanPlayer, 
	                              Player aiPlayer, 
	                              int turnID) {
	    string data;
	    
	    // 包含所有重要游戏状态
	    for (int i = 0; i < SIZE; i++) {
	        for (int j = 0; j < SIZE; j++) {
	            data += static_cast<char>(board.getCell(i, j));
	        }
	    }
	    
	    data += static_cast<char>(board.getCurrentPlayer());
	    data += static_cast<char>(board.getWinner());
	    data += static_cast<char>(board.getGameover());
	    data += static_cast<char>(humanPlayer);
	    data += static_cast<char>(aiPlayer);
	    
	    // 添加turnID（确保字节顺序一致）
	    for (size_t i = 0; i < sizeof(turnID); i++) {
	        data += static_cast<char>((turnID >> (8 * i)) & 0xFF);
	    }
	    
	    return FileUtils::Calculate(data.c_str(), data.length());
	}
    
    static bool isFileCorrupted(const string& filepath) {
	    ifstream file(filepath, ios::binary);  // 使用二进制模式
	    FileGuard guard(file);
	    if (!file.is_open()) {
	        return true;
	    }
	    
	    try {
	        // 检查文件大小
	        file.seekg(0, ios::end);
	        streampos fileSize = file.tellg();
	        file.seekg(0, ios::beg);
	        
	        // 合理的文件大小范围（根据实际数据结构调整）
	        if (fileSize < 100 || fileSize > 100000) {  
	            return true;
	        }
	        
	        // 读取整个文件到字符串
	        string content((istreambuf_iterator<char>(file)), 
	                      istreambuf_iterator<char>());
	        file.close();
	        
	        // 使用istringstream解析
	        istringstream iss(content);
	        
	        // 检查魔数
	        string magic;
	        if (!getline(iss, magic)) return true;
	        if (magic != "AMAZONS_SAVE") return true;
	        
	        // 读取版本号
	        int version;
	        if (!(iss >> version)) return true;
	        
	        // 版本兼容性：只拒绝过高版本
	        if (version != GAME_FILE_VERSION) {
	            cerr << "文件版本非程序当前版本" << endl;
	            return true;
	        }
	        
	        // 跳过可能的换行符
	        iss.ignore(numeric_limits<streamsize>::max(), '\n');
	        
	        // 读取玩家信息
	        string hc, ac;
	        if (!getline(iss, hc) || !getline(iss, ac)) return true;
	        if (hc != "X" && hc != "O") return true;
	        if (ac != "X" && ac != "O") return true;
	        
	        // 读取回合数
	        int turnID;
	        if (!(iss >> turnID)) return true;
	        if (turnID < 0 || turnID > 56) return true;  // 扩大合理范围
	        
	        // 跳过换行符
	        iss.ignore(numeric_limits<streamsize>::max(), '\n');
	        
	        // 读取当前玩家和获胜者
	        string playerStr, winnerStr;
	        if (!getline(iss, playerStr) || !getline(iss, winnerStr)) return true;
	        if (playerStr != "X" && playerStr != "O") return true;
	        if (winnerStr != "X" && winnerStr != "O" && winnerStr != ".") return true;
	        
	        // 读取游戏结束标志
	        string gameoverStr;
	        if (!getline(iss, gameoverStr)) return true;
	        
	        // 检查棋盘数据行数
	        int boardLines = 0;
	        string line;
	        while (getline(iss, line)) {
	            if (line.find("CHECKSUM:") == 0) break;
	            if (line.length() != SIZE) return true;  // 每行应该是8个字符
	            for (char c : line) {
	                if (c != 'X' && c != 'O' && c != '.' && c != '#') {
	                    return true;
	                }
	            }
	            boardLines++;
	            if (boardLines > SIZE) return true;
	        }
	        
	        if (boardLines != SIZE) return true;  // 应该有8行棋盘数据
	        
	    } catch (const exception& e) {
	        cerr << "文件检查异常: " << e.what() << endl;
	        return true;
	    } catch (...) {
	        return true;
	    }
	    
	    return false;
	}
    
    static string getBackupFileName(const string& originalFile) {
        string backup = originalFile;
        size_t dotPos = backup.find_last_of('.');
        if (dotPos != string::npos) {
            backup = backup.substr(0, dotPos) + "_backup" + backup.substr(dotPos);
        } else {
            backup += "_backup";
        }
        return backup;
    }
    
    static vector<string> listFilesInDirectory(const string& folderPath, const string& extension = "") {
        vector<string> files;
        string searchPath = folderPath + "\\*.*";
        WIN32_FIND_DATAA findData;
        HANDLE hFind = FindFirstFileA(searchPath.c_str(), &findData);
        
        if (hFind == INVALID_HANDLE_VALUE) {
            CreateDirectoryA(folderPath.c_str(), NULL);
            return files;
        }
        
        do {
            if (strcmp(findData.cFileName, ".") == 0 || 
                strcmp(findData.cFileName, "..") == 0) {
                continue;
            }
            
            if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                string filename = findData.cFileName;
                
                // 如果有指定扩展名，进行过滤
                if (!extension.empty()) {
                    if (filename.length() >= extension.length() &&
                        filename.compare(filename.length() - extension.length(), 
                                       extension.length(), extension) == 0) {
                        files.push_back(filename);
                    }
                } else if (filename.find(".amz") != string::npos) {
                    files.push_back(filename);
                }
            }
        } while (FindNextFileA(hFind, &findData) != 0);
        
        FindClose(hFind);
        sort(files.begin(), files.end());
        return files;
    }
    
    static bool ensureDirectoryExists(const string& dirPath) {
        DWORD fileAttributes = GetFileAttributesA(dirPath.c_str());
        if (fileAttributes == INVALID_FILE_ATTRIBUTES) {
            return CreateDirectoryA(dirPath.c_str(), NULL) != 0;
        }
        return (fileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
    }
    
    // 检查文件是否存在
	static bool fileExists(const string& filepath) {
	    ifstream file(filepath);
	    return file.is_open();
	}
	
	static string generateUniqueFilename(const string& baseName, const string& extension, const string& folderPath = "saves") {
	    string filename = baseName + extension;
	    string fullPath = folderPath + "/" + filename;
	    if (!fileExists(fullPath)) {
	        return filename;
	    }
	    
	    // 如果存在，添加序号
	    for (int i = 1; i <= 1000; i++) {
	        filename = baseName + "_" + to_string(i) + extension;
	        fullPath = folderPath + "/" + filename;
	        if (!fileExists(fullPath)) {
	            return filename;
	        }
	    }
	    
	    // 如果1000个序号都用完了，使用时间戳
	    auto now = chrono::system_clock::now();
	    auto timestamp = chrono::duration_cast<chrono::seconds>(
	        now.time_since_epoch()).count();
	    filename = baseName + "_" + to_string(timestamp) + extension;
	    return filename;
	}
};

struct ReplayMove {
    Player player; 
    Move move;
    Board boardState;
    int turnID;
    
    string serialize() const {
        return string(1, UIUtils::Player2char(player)) + " " + 
               to_string(turnID) + " " + 
               move.serialize();
    }
    
    static ReplayMove deserialize(const string& str) {
        ReplayMove rm;
        istringstream iss(str);
        char pl;
        iss >> pl >> rm.turnID;
        rm.player = UIUtils::char2Player(pl);
        
        string moveStr;
        getline(iss, moveStr);  // 读取剩余的移动数据
        rm.move = Move::deserialize(moveStr);
        return rm;
    }
};

class ReplayManager{
	private:
	GameState* state;
	vector<ReplayMove> replayMoves;
	
	public:
	ReplayManager(GameState* st) {
		state = st;
		replayMoves.reserve(100);
	}
	
    void viewReplay() {
        if (replayMoves.empty()) {
            cout << "没有可查看的复盘记录" << endl;
            return;
        }
        cin.ignore(numeric_limits<streamsize>::max(), '\n');
        GameState savegame = *state;
        Board tmpb = Board();
        state->setTurnID(0);
        state->setBoard(tmpb);
        for (size_t i = 0; i < replayMoves.size(); i++) {
        	system("cls");
	        cout << "\n========== 复盘查看 ==========" << endl;
	        cout << "按 Enter 键查看下一步，输入 'q' 退出复盘" << endl;
            tmpb.makeMoves(replayMoves[i].move);
            state->setTurnID(i + 1);
            UIUtils::showMove(state, replayMoves[i].move);
            state->setBoard(tmpb);
            cout << endl;
            UIUtils::output_move(replayMoves[i].move);
            cout << "\n继续下一步? (按 Enter 继续, 输入 'q' 退出): ";
            string input;
            getline(cin, input);
            if (input == "q" || input == "Q") {
                break;
            }
        }
        state->setTurnID(savegame.getTurnID());
        state->setBoard(savegame.getBoard());
        cout << "复盘结束" << endl;
    }
    
    void addReplayMove(const Move& move, Player player, int turnID) {
        ReplayMove rm;
        rm.player = player;
        rm.move = move;
        rm.boardState = state->getBoard();
        rm.turnID = turnID;
        replayMoves.push_back(rm);
    }
    
    vector<ReplayMove> getReplayMoves() {
    	return replayMoves;
	}
	
	void pushReplayMoves(ReplayMove move) {
		replayMoves.push_back(move);
	}
	
	void clearReplayMoves() {
		replayMoves.clear();
	}
};

class IPlayer {
public:
    virtual Move getMove(GameState* state) = 0;
    virtual ~IPlayer() = default;
};

class HumanPlayer : public IPlayer {
public:
	HumanPlayer() {
		
	}
	
    Move getMove(GameState* state) {
    	part0:
    	system("cls");
	    pair<int, int> selectedPiece;
	    UIUtils::UIBoard.updateFromBoard(state->getBoard());
	    UIUtils::printBoard(state);
	    
	    cout << "\n选择要移动的棋子（输入行列，如: 0 2）：" << endl;
	    cout << "输入 'm' 显示游戏菜单" << endl;
	    cout << "请输入: ";
	    
	    cin0:
	    string input;
	    cin >> input;
	    
	    if (input == "m" || input == "M") {
	        return Move();
	    }
	    try {
	        int y = stoi(input);
	        int x;
	        cin >> x;
	        
	        if (x < 0 || x >= SIZE || y < 0 || y >= SIZE) {
	            cout << "非法位置，请重新输入！" << endl;
	            cin.clear();
	        	cin.ignore(numeric_limits<streamsize>::max(), '\n');
	            goto cin0;
	        }
	        if (state->getBoard().getCell(x, y) != state->getHumanPlayer()) {
	            cout << "这不是你的棋子，请重新输入！" << endl;
	            cin.clear();
	        	cin.ignore(numeric_limits<streamsize>::max(), '\n');
	            goto cin0;
	        }
	        selectedPiece = {x, y};
	    } catch (...) {
	        cout << "输入格式错误！" << endl;
	        cin.clear();
	        cin.ignore(numeric_limits<streamsize>::max(), '\n');
	        goto cin0;
	    }
        Move result;
        result.po0 = selectedPiece;
        
        part1:
        UIUtils::UIBoard.updateFromBoard(state->getBoard());
        UIUtils::UIBoard.showMoveOptions(selectedPiece); 
        UIUtils::printBoard(state);
        cout << "\n选择棋子移动目标位置（输入行列，如: 3 4）：" << endl;
        cout << "输入 -1 -1 重新选择棋子" << endl;
        
        cin1:
        pair<int, int> a1 = UIUtils::inputPair();
        if (a1.first == -1 && a1.second == -1) {
            goto part0;
        }
        if (UIUtils::UIBoard.getCell(a1.first, a1.second) != 4) {
            cout << "不能移动到这里，请重新输入！" << endl;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            goto cin1;
        }
        result.po1 = a1;
        
        part2:
        UIUtils::UIBoard.updateFromBoard(state->getBoard());
        UIUtils::UIBoard.showObstacleOptions(selectedPiece, a1);
        UIUtils::printBoard(state);
        cout << "\n选择障碍放置位置（输入行列，如: 3 4）：" << endl;
        cout << "输入 -1 -1 重新选择移动目标" << endl;
        
        cin2:
        pair<int, int> a2;
        a2 = UIUtils::inputPair();
        if (a2.first == -1 && a2.second == -1) {
            goto part1;
        }
        if (UIUtils::UIBoard.getCell(a2.first, a2.second) != 5 && UIUtils::UIBoard.getCell(a2.first, a2.second) != 4) {
            cout << "不能在这里放障碍，请重新输入：" << endl;
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            goto cin2;
        }
        
        result.po2 = a2;
        UIUtils::UIBoard.updateFromBoard(state->getBoard());
        UIUtils::UIBoard.showLastOptions(result);
        UIUtils::printBoard(state);
	    cout << "\n确认移动？ 1. 确定 2. 取消并重新选择障碍" << endl;
	    int op = UIUtils::getMenuChoice(2);
	    if (op == 1) {
	    	cout << endl << "已完成移动！" << endl; 
	        return result;
	    } else {
	        goto part2; 
	    }
        return result;
    }
};

class AIPlayer : public IPlayer {
public:
    AIPlayer() {
    	Board st = Board();
    	mcts = new OptimizedMCTS(st, 1000, 1);
	}
	
    Move getMove(GameState* state) override {
    	system("cls");
    	UIUtils::UIBoard.updateFromBoard(state->getBoard());
	    UIUtils::printBoard(state);
	    cout << "AI正在思考..." << endl;
        Move move = mcts->makeBestMove();
		UIUtils::showMove(state, move);
		return move;
	}
	
	void updateMove(Move move) {
		mcts->update_root(move);
	}
	
	void updateRoot(GameState* state) {
		Board st = state->getBoard();
		mcts = new OptimizedMCTS(st, 1000, state->getTurnID());
	}
    
private:
    OptimizedMCTS* mcts;
};

class PlayerManager{
	private:
	HumanPlayer* human;
	AIPlayer* ai;
	
	public:
	PlayerManager() {
		human = new HumanPlayer();
		ai = new AIPlayer();
	}
		
	IPlayer* curPlayer(GameState* state) {
		if (state->isHuman()) return human;
		else return ai;
	}
	
	void updateMove(Move move) {
		ai->updateMove(move);
	}
	
	void updateRoot(GameState* state) {
		ai->updateRoot(state);
	}
};

class FileManager {
	GameState* state;
	ReplayManager* replay;
	
	public:
	
	FileManager(GameState* st, ReplayManager* re) : state(st), replay(re) {}
	
	bool saveGame() {
        string savesDir = "saves";
        FileUtils::ensureDirectoryExists(savesDir);
        
        system("cls");
        cout << "========== 保存游戏 ==========" << endl;
        
        // 列出已有存档
        vector<string> saveFiles = FileUtils::listFilesInDirectory(savesDir);
        if (!saveFiles.empty()) {
            cout << "\n当前存档列表:" << endl;
            for (size_t i = 0; i < saveFiles.size(); i++) {
                string fullPath = savesDir + "/" + saveFiles[i];
                cout << i + 1 << ". " << saveFiles[i] << endl;
            }
        }
        
        string baseFilename;
        string finalFilename;
        bool saveCancelled = false;
        
        while (!saveCancelled) {
        	cout << endl;
            cout << "请输入保存文件名 (不需要扩展名): ";
            baseFilename = UIUtils::inputFileName();
            
            string filenameWithExt = baseFilename + ".amz";  // 使用自定义扩展名
            string fullPath = savesDir + "/" + filenameWithExt;
            
            if (FileUtils::fileExists(fullPath)) {
                UIUtils::showOverwriteMenu(filenameWithExt);
                int choice;
                choice = UIUtils::getMenuChoice(4);
                
                switch (choice) {
                    case 1: {
                        cout << endl << "确认覆盖文件 '" << filenameWithExt << "'? (y/n): ";
                        char confirm;
                        cin >> confirm;
                        cin.ignore(numeric_limits<streamsize>::max(), '\n');
                        if (confirm == 'y' || confirm == 'Y') {
                            finalFilename = filenameWithExt;
                            saveCancelled = false;
                        } else {
                            continue;
                        }
						break;
					}
                        
                    case 2: 
                        finalFilename = FileUtils::generateUniqueFilename(baseFilename, ".amz", savesDir);
                        cout << endl << "将保存为新文件: " << finalFilename << endl;
                        saveCancelled = false;
                        break;
                        
                    case 3: 
                        continue; 
                        
                    case 4: 
                        cout << endl << "保存已取消。" << endl;
                        return false;
                }
            } else {
                finalFilename = filenameWithExt;
                saveCancelled = false;
            }
            
            if (!saveCancelled) {
                break; 
            }
        }
        
        string fullPath = savesDir + "/" + finalFilename;
        
        cout << "\n正在保存到: " << finalFilename << endl;
        cout << "路径: " << fullPath << endl;
        
        if (saveGameState(fullPath)) {
            cout << "游戏已成功保存！" << endl;
            cout << "存档包含游戏状态和完整复盘记录。" << endl << endl;
            string backupFile = FileUtils::getBackupFileName(fullPath);
            if (CopyFileA(fullPath.c_str(), backupFile.c_str(), FALSE)) {
                cout << "已创建备份: " << backupFile << endl;
            }
            else {
            	cout << "备份创建失败！" << endl;
			}
            return true;
        } else {
            cout << "保存失败！" << endl;
            return false;
        }
    }
    
    bool saveGameState(const string& filename) {
        try {
            ofstream file(filename, ios::binary);
            if (!file.is_open()) {
                cerr << "无法打开文件: " << filename << endl;
                return false;
            }
            
            // 写入文件头信息
            file << "AMAZONS_SAVE" << endl;  // 魔数标识
            file << GAME_FILE_VERSION << endl;
            
            // 写入游戏基本信息
            file << UIUtils::Player2char(state->getHumanPlayer()) << endl;
            file << UIUtils::Player2char(state->getAIPlayer()) << endl;
            file << state->getTurnID() << endl;
            file << UIUtils::Player2char(state->getBoard().getCurrentPlayer()) << endl;
            file << UIUtils::Player2char(state->getWinner()) << endl;
            file << state->getBoard().getGameover() << endl;
            
            // 写入棋盘状态
            for (int i = 0; i < SIZE; i++) {
                for (int j = 0; j < SIZE; j++) {
                    char c = UIUtils::Player2char(state->getBoard().getCell(i, j)); 
                    file << c;
                }
                file << endl;
            }
            // 写入校验和（棋盘状态）
            uint32_t checksum = FileUtils::calculateSaveChecksum(state->getBoard(), state->getHumanPlayer(), 
			                                                     state->getAIPlayer(), state->getTurnID());
            file << "CHECKSUM:" << checksum << endl;
            
            // 写入复盘记录
            file << replay->getReplayMoves().size() << endl;
            for (const auto& rm : replay->getReplayMoves()) {
                file << rm.serialize() << endl;
            }
            
            // 写入文件结束标记
            file << "EOF" << endl;
            file.close();
            
            // 验证文件是否完整写入
            ifstream checkFile(filename);
            string lastLine, tmp;
            while (getline(checkFile, lastLine)) tmp = lastLine;
            checkFile.close();
            
            if (tmp != "EOF") {
                cerr << "警告：文件可能未完整写入" << endl;
                // 删除不完整文件
                remove(filename.c_str());
                return false;
            }
            return true;
            
        } catch (const exception& e) {
            cerr << "保存游戏时发生错误: " << e.what() << endl;
            return false;
        } catch (...) {
            cerr << "保存游戏时发生未知错误" << endl;
            return false;
        }
    }
    
    bool loadGame() {
        string savesDir = "saves";
        system("cls");
        cout << "========== 加载游戏 ==========" << endl;
        
        // 列出存档文件并让用户选择
        vector<string> saveFiles = FileUtils::listFilesInDirectory(savesDir, ".amz");
        if (saveFiles.empty()) {
            cout << "没有找到存档文件。" << endl;
            return false;
        }
        
        string selectedFile = UIUtils::selectFileFromList(saveFiles, "存档");
        if (selectedFile.empty()) {
            return false;
        }
        
        string fullPath = savesDir + "/" + selectedFile;
        cout << endl;
        // 检查文件是否损坏
        if (!FileUtils::isFileCorrupted(fullPath) && loadGameState(fullPath)) {
            cout << "游戏已成功加载: " << selectedFile << endl;
            cout << "包含 " << replay->getReplayMoves().size() << " 步复盘记录" << endl;
            return true;
        } else {
            cout << "加载失败！文件可能已损坏。" << endl;
            
            // 尝试加载备份文件
            string backupFile = FileUtils::getBackupFileName(fullPath);
            if (FileUtils::fileExists(backupFile)) {
                cout << "是否尝试加载备份文件？(y/n): ";
                char tryBackup;
                cin >> tryBackup;
                if (tryBackup == 'y' || tryBackup == 'Y') {
                    if (loadGameState(backupFile)) {
                        cout << "从备份文件成功恢复！" << endl;
                        return true;
                    }
                }
            }
            
            return false;
        }
    }
    
    bool loadGameState(const string& filename) {
        try {
            ifstream file(filename);
            FileGuard guard(file);
            if (!file.is_open()) {
                cerr << "无法打开文件: " << filename << endl;
                return false;
            }
            
            // 验证文件头
            string magic;
            if (!getline(file, magic) || magic != "AMAZONS_SAVE") {
                cerr << "无效的游戏文件格式" << endl;
                return false;
            }
            
            // 读取版本号
            int version;
            if (!(file >> version)) {
                cerr << "无法读取版本号" << endl;
                return false;
            }
            
            // 版本兼容性处理
            if (version > GAME_FILE_VERSION) {
                cerr << "文件版本过高，请更新程序" << endl;
                return false;
            }
            
            // 读取游戏基本信息
            char hc, ac;
            file >> hc >> ac;
            state->setHumanPlayer(UIUtils::char2Player(hc));
            state->setAIPlayer(UIUtils::char2Player(ac));
            
            int turnID;
            file >> turnID;
            state->setTurnID(turnID);
            
            string playerStr, winnerStr;
            bool gameoverFlag;
            file >> playerStr >> winnerStr >> gameoverFlag;
            Board b;
            b.setCurrentPlayer((playerStr == "X") ? Player::X : (playerStr == "O") ? Player::O : Player::NONE);
            b.setWinner((winnerStr == "X") ? Player::X : (winnerStr == "O") ? Player::O : Player::NONE);
            b.setGameover(gameoverFlag);
            
            // 读取棋盘状态
            for (int i = 0; i < SIZE; i++) {
                string line;
                if (!(file >> line) || line.length() != SIZE) {
                    cerr << "棋盘数据损坏" << endl;
                    return false;
                }
                
                for (int j = 0; j < SIZE; j++) {
                    b.setCell(i, j, UIUtils::char2Player(line[j]));
                }
            }
            
            state->setBoard(b);
            
            // 验证校验和
            string checksumLine;
            file.ignore();  // 跳过换行符
            getline(file, checksumLine);
            
            if (checksumLine.find("CHECKSUM:") != 0) {
                cerr << "校验和信息缺失" << endl;
                return false;
            }
            uint32_t storedChecksum = stoul(checksumLine.substr(9));
            uint32_t calculatedChecksum = FileUtils::calculateSaveChecksum(b, state->getHumanPlayer(), state->getAIPlayer(), state->getTurnID());
            
            if (storedChecksum != calculatedChecksum) {
                cerr << "数据校验失败" << endl;
                return false;
            }
            
            // 读取复盘记录
            replay->clearReplayMoves();
            int replaySize;
            if (!(file >> replaySize)) {
                cerr << "无法读取复盘记录数量" << endl;
                return false;
            }
            
            file.ignore();  // 跳过换行符
            
            for (int i = 0; i < replaySize; i++) {
                string line;
                if (!getline(file, line)) {
                    cerr << "复盘记录不完整" << endl;
                    return false;
                }
                
                try {
                    ReplayMove rm = ReplayMove::deserialize(line);
                    replay->pushReplayMoves(rm);
                } catch (...) {
                    cerr << "第 " << i + 1 << " 步复盘记录格式错误" << endl;
                    return false;
                }
            }
            
            // 验证文件结束标记
            string eofMarker;
            getline(file, eofMarker);
            if (eofMarker != "EOF") {
                cerr << "警告：文件可能未完整结束" << endl;
            }
            
            file.close();
            return true;
            
        } catch (const exception& e) {
            cerr << "加载游戏时发生错误: " << e.what() << endl;
            return false;
        } catch (...) {
            cerr << "加载游戏时发生未知错误" << endl;
            return false;
        }
    }
    
    void viewReplayFromFile() {
        string savesDir = "saves";
        FileUtils::ensureDirectoryExists(savesDir);
        
        system("cls");
        cout << "========== 加载复盘 ==========" << endl;
        
        vector<string> gameFiles = FileUtils::listFilesInDirectory(savesDir, ".amz");
        if (gameFiles.empty()) {
            cout << "没有找到游戏文件。" << endl;
            return;
        }
        
        string selectedFile = UIUtils::selectFileFromList(gameFiles, "游戏存档");
        string fullPath = savesDir + "/" + selectedFile;
        
        if (loadGameState(fullPath)) {
            if (!replay->getReplayMoves().empty()) {
            	cout << "复盘加载成功！" << endl; 
            	Sleep(1000);
                replay->viewReplay();
            } else {
                cout << "该存档没有复盘记录" << endl;
                Sleep(1000);
            }
        }
    }
};

class GameManager {
private:
    GameState* state;
    ReplayManager* replay;
    FileManager* filesys;
    PlayerManager* players;
    
    bool gameRunning = true;
    
public:
    GameManager() {
    	state = new GameState();
    	replay = new ReplayManager(state);
    	filesys = new FileManager(state, replay);
    	players = new PlayerManager();
	}
    
    void newGame() {
        replay->clearReplayMoves();
        cout << endl << "请选择先手还是后手:" << endl;
    	cout << "1. 先手(黑棋)" << endl;
	    cout << "2. 后手(白棋)" << endl;
	    cout << "请选择 (1-2): ";
	    
	    int choice;
	    choice = UIUtils::getMenuChoice(2);
	    
	    if (choice == 1) {
	        state->setHumanPlayer(Player::X);
	        state->setAIPlayer(Player::O);
	    } else {
	        state->setHumanPlayer(Player::O);
	        state->setAIPlayer(Player::X);
	    }
	    Board tmp = Board();
	    state->setBoard(tmp);
	    state->setTurnID(1);
	    players->updateRoot(state);
        cout << endl << "新游戏已开始!" << endl;
    }
    
    void addMove(Move move) {
    	addReplayMove(move, state->getCurrentPlayer(), state->getTurnID());
    	players->updateMove(move);
	    state->updateMove(move);
	}
	
	void addReplayMove(const Move& move, Player player, int turnID) {
        ReplayMove rm;
        rm.player = player;
        rm.move = move;
        rm.boardState = state->getBoard();
        rm.turnID = turnID;
        replay->pushReplayMoves(rm);
    }
    
    void play2() {
		Sleep(2000);
		system("cls");
	    while (!state->getGameover()) {
	        IPlayer* curPlayer = players->curPlayer(state);
	        Move move;
	        while (true) {
	        	move = curPlayer->getMove(state);
	        	if (move == Move()) {
	        		UIUtils::displayInGameMenu();
	        		int choice;
	        		choice = UIUtils::getMenuChoice(4);
	        		
	        		switch (choice) {
	        			case 1: break;
	        			case 2: filesys->saveGame(); break;
	        			case 3: {
	        				replay->viewReplay();
							break;
						}
	        			case 4: {
	        				cout << "对局可能未保存，是否保存棋盘？(y/n)" << endl;
	        				while (true) {
	        					char c = getchar();
	        					if (c == 'y') {
	        						filesys->saveGame();
	        						break;
								}
								else if (c == 'n') {
									break; 
								}
							}
							return;
						}
					}
					Sleep(1000);
					continue;
				}
				break;
			}
			addMove(move);
	        Sleep(2000);
	    }
	    system("cls");
	    UIUtils::printBoard(state);
	    cout << endl << "游戏结束! ";
	    if (state->getWinner() == state->getHumanPlayer()) {
	        cout << "玩家获胜!" << endl;
	    } else {
	        cout << "AI获胜!" << endl;
	    }
	    cout << "是否保存复盘? (y/n): ";
	    char saveChoice;
	    cin >> saveChoice;
	    if (saveChoice == 'y' || saveChoice == 'Y') {
	        filesys->saveGame();
	    }
	}
    
    void play() {
		while (gameRunning) {
	        UIUtils::displayMenu();
	        int choice = UIUtils::getMenuChoice(4);
	        switch (choice) {
	            case 1: {
	            	newGame();
	            	play2();
					break;
				}
	            case 2:
	                if (filesys->loadGame()) {
	                	players->updateRoot(state);
	                    cout << "游戏马上开始！" << endl; 
	                    play2();
	                }
	                break;
	            case 3:
	                filesys->viewReplayFromFile();
	                break;
	            default:
	            	cout << endl;
	                cout << "感谢游玩!" << endl;
	                gameRunning = false;
	                break;
	        }
	        Sleep(1000);
		}
	}
};

int main() {
    GameManager game;
    game.play();
    return 0;
}
