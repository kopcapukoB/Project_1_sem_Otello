#include <iostream>
#include <vector>
#include <string>
#include <cctype>
#include <limits>
#include <algorithm>
#include <chrono>
#include <thread>
#include <array>
#include "otello_graph.h"

using namespace std;

const int BOARD_SIZE = 8;
const int EMPTY = 0;
const int BLACK = 1;
const int WHITE = 2;

class ReversiGame {
private:
    vector<vector<int>> board;
    int player1;           // Игрок 1 (всегда Черные)
    int player2;           // Игрок 2 (всегда Белые)
    int currentPlayer;
    bool gameOver;
    int searchDepth;
    Graphics graphics;
    bool graphicsMode;
    bool waitingForHumanMove;
    bool vsAI;             // Режим игры: true - против ИИ, false - два игрока

public:
    ReversiGame() : graphics(800, 800), graphicsMode(false), waitingForHumanMove(false), vsAI(true) {
        initializeBoard();
        gameOver = false;
        searchDepth = 3; // Глубина поиска по умолчанию
        player1 = BLACK; // Игрок 1 всегда Черные
        player2 = WHITE; // Игрок 2 всегда Белые
    }

    void setGameMode(bool aiMode) {
        vsAI = aiMode;
        if (vsAI) {
            cout << "Режим игры: против ИИ\n";
        } else {
            cout << "Режим игры: два игрока на одном компьютере\n";
        }
    }

    void setGraphicsMode(bool useGraphics) {
        graphicsMode = useGraphics;
    }

    void initializeBoard() {
        board.resize(BOARD_SIZE, vector<int>(BOARD_SIZE, EMPTY));
        
        // Начальная расстановка фишек
        board[3][3] = WHITE;
        board[3][4] = BLACK;
        board[4][3] = BLACK;
        board[4][4] = WHITE;
    }

    void setSearchDepth(int depth) {
        searchDepth = depth;
        if (vsAI) {
            cout << "Глубина поиска ИИ установлена: " << depth << " ходов\n";
        }
    }
    
    //Вывод доски в консольном режиме
    void printBoard() {
        if (!graphicsMode) {
            cout << "\n  ";
            for (int i = 0; i < BOARD_SIZE; i++) {
                cout << " " << i + 1 << " ";
            }
            cout << "\n";
            
            for (int i = 0; i < BOARD_SIZE; i++) {
                cout << char('A' + i) << " ";
                for (int j = 0; j < BOARD_SIZE; j++) {
                    cout << "[" << board[i][j] << "]";
                }
                cout << "\n";
            }
        }
        cout << "Текущий игрок: " << (currentPlayer == BLACK ? "Черные (1)" : "Белые (2)") << "\n";
        
        // В режиме двух игроков показываем, чей сейчас ход
        if (!vsAI) {
            if (currentPlayer == BLACK) {
                cout << "Ход Игрока 1 (Черные)\n";
            } else {
                cout << "Ход Игрока 2 (Белые)\n";
            }
        }
    }
    
    //Обновление доски
    void updateGraphics() {
        if (!graphicsMode) return;
        
        // Конвертируем вектор доски в массив для графики
        std::array<std::array<int, 8>, 8> boardArray;
        for (int i = 0; i < BOARD_SIZE; i++) {
            for (int j = 0; j < BOARD_SIZE; j++) {
                boardArray[i][j] = board[i][j];
            }
        }
        
        // Обновляем графическую доску
        graphics.setBoard(boardArray);
        
        // Показываем допустимые ходы для текущего игрока
        graphics.setValidMoves(getValidMoves(currentPlayer));
        graphics.setShowValidMoves(true);
        
        // Устанавливаем текущего игрока
        graphics.setCurrentPlayer(currentPlayer);
        
        // Обрабатываем события и рендерим
        graphics.handleEvents();
        graphics.render();
    }

    void setupGraphicsCallback() {
        graphics.setMoveCallback([this](int row, int col) {
            if (currentPlayer == BLACK || currentPlayer == WHITE) {
                if (isValidMove(row, col, currentPlayer)) {
                    makeMove(row, col, currentPlayer);
                    cout << "Ход сделан: " << char('A' + row) << col + 1 << "\n";
                    
                    // Переключаем на следующего игрока
                    currentPlayer = (currentPlayer == BLACK) ? WHITE : BLACK;
                    waitingForHumanMove = false;
                    
                    // Проверяем состояние игры
                    updateGameState();
                    
                    // Если игра против ИИ и сейчас ход ИИ
                    if (vsAI && currentPlayer == player2) {
                        updateGraphics();
                        std::this_thread::sleep_for(std::chrono::milliseconds(200));
                        makeAIMove();
                        currentPlayer = player1; // Переключаем обратно на человека
                        updateGameState();
                    }
                }
            }
        });
    }

    //Проверка хода на допустимость
    bool isValidMove(int row, int col, int player) {
        // Проверка границ и пустоты клетки
        if (row < 0 || row >= BOARD_SIZE || col < 0 || col >= BOARD_SIZE || board[row][col] != EMPTY) {
            return false;
        }

        int opponent = (player == BLACK) ? WHITE : BLACK;
        bool valid = false;

        // Проверка всех 8 направлений
        int directions[8][2] = {{-1, -1}, {-1, 0}, {-1, 1},
                               {0, -1},           {0, 1},
                               {1, -1},  {1, 0},  {1, 1}};

        for (auto& dir : directions) { //Разобраться (rangebasedfor)
            int dr = dir[0], dc = dir[1];
            int r = row + dr, c = col + dc;
            bool foundOpponent = false;

            // Ищем фишки противника в этом направлении
            while (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && board[r][c] == opponent) {
                foundOpponent = true;
                r += dr;
                c += dc;
            }

            // Если после фишек противника нашли свою фишку - ход валидный
            if (foundOpponent && r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && board[r][c] == player) {
                valid = true;
                break;
            }
        }

        return valid;
    }

    vector<pair<int, int>> getValidMoves(int player) {
        vector<pair<int, int>> moves;
        for (int i = 0; i < BOARD_SIZE; i++) {
            for (int j = 0; j < BOARD_SIZE; j++) {
                if (isValidMove(i, j, player)) {
                    moves.push_back({i, j});
                }
            }
        }
        return moves;
    }

    //Функция для выполнения хода и переворота всех фишек
    void makeMove(int row, int col, int player) {
        if (!isValidMove(row, col, player)) {
            return;
        }

        int opponent = (player == BLACK) ? WHITE : BLACK;
        board[row][col] = player;

        // Переворачиваем фишки во всех допустимых направлениях
        int directions[8][2] = {{-1, -1}, {-1, 0}, {-1, 1},
                               {0, -1},           {0, 1},
                               {1, -1},  {1, 0},  {1, 1}};

        for (auto& dir : directions) {
            int dr = dir[0], dc = dir[1];
            int r = row + dr, c = col + dc;
            vector<pair<int, int>> toFlip;

            // Собираем фишки для переворота в этом направлении
            while (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && board[r][c] == opponent) {
                toFlip.push_back({r, c});
                r += dr;
                c += dc;
            }

            // Если в конце цепочки наша фишка - переворачиваем все собранные фишки
            if (r >= 0 && r < BOARD_SIZE && c >= 0 && c < BOARD_SIZE && board[r][c] == player) {
                for (auto& pos : toFlip) {
                    board[pos.first][pos.second] = player;
                }
            }
        }
        
        // Обновляем графику после хода
    }

    // Оценочная функция - считает разницу в фишках (только для ИИ)
    int evaluateBoard() {
        int aiScore = 0, humanScore = 0;
        
        for (int i = 0; i < BOARD_SIZE; i++) {
            for (int j = 0; j < BOARD_SIZE; j++) {
                if (board[i][j] == player2) aiScore++;     // ИИ всегда player2 (Белые)
                else if (board[i][j] == player1) humanScore++; // Человек всегда player1 (Черные)
            }
        }
        return aiScore - humanScore;
    }

    // Минимакс алгоритм с альфа-бета отсечением (только для ИИ)
    int minimax(int depth, int alpha, int beta, bool maximizingPlayer) {
        if (depth == 0 || gameOver) {
            return evaluateBoard();
        }

        int currentPlayer = maximizingPlayer ? player2 : player1; // player2 - ИИ, player1 - человек
        vector<pair<int, int>> moves = getValidMoves(currentPlayer);

        if (moves.empty()) {
            // Если нет ходов, переходим к следующему игроку
            return minimax(depth - 1, alpha, beta, !maximizingPlayer);
        }

        if (maximizingPlayer) {
            int maxEval = numeric_limits<int>::min();
            for (auto& move : moves) {
                // Сохраняем текущее состояние доски
                vector<vector<int>> tempBoard = board;
                
                // Делаем ход
                makeMove(move.first, move.second, player2); // ИИ ходит
                
                // Рекурсивно оцениваем
                int eval = minimax(depth - 1, alpha, beta, false);
                maxEval = max(maxEval, eval);
                
                // Восстанавливаем доску
                board = tempBoard;
                
                // Альфа-бета отсечение
                alpha = max(alpha, eval);
                if (beta <= alpha) break;
            }
            return maxEval;
        } else {
            int minEval = numeric_limits<int>::max();
            for (auto& move : moves) {
                // Сохраняем текущее состояние доски
                vector<vector<int>> tempBoard = board;
                
                // Делаем ход
                makeMove(move.first, move.second, player1); // Человек ходит
                
                // Рекурсивно оцениваем
                int eval = minimax(depth - 1, alpha, beta, true);
                minEval = min(minEval, eval);
                
                // Восстанавливаем доску
                board = tempBoard;
                
                // Альфа-бета отсечение
                beta = min(beta, eval);
                if (beta <= alpha) break;
            }
            return minEval;
        }
    }

    // Нахождение лучшего хода для ИИ
    pair<int, int> findBestMove() {
        vector<pair<int, int>> moves = getValidMoves(player2); // ИИ - player2
        
        if (moves.empty()) return {-1, -1};
        
        int bestValue = numeric_limits<int>::min();
        pair<int, int> bestMove = moves[0];
        
        for (auto& move : moves) {
            // Сохраняем текущее состояние доски
            vector<vector<int>> tempBoard = board;
            
            // Делаем ход
            makeMove(move.first, move.second, player2); // ИИ ходит
            
            // Оцениваем ход
            int moveValue = minimax(searchDepth - 1, numeric_limits<int>::min(), 
                                  numeric_limits<int>::max(), false);
            
            // Восстанавливаем доску
            board = tempBoard;
            
            if (moveValue > bestValue) {
                bestValue = moveValue;
                bestMove = move;
            }
        }
        
        return bestMove;
    }

    //Выполнение хода ИИ
    void makeAIMove() {
        if (!graphicsMode) {
            cout << "ИИ думает...\n";
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(200));
        pair<int, int> bestMove = findBestMove();
        
        if (bestMove.first != -1) {
            cout << "ИИ ходит: " << char('A' + bestMove.first) << bestMove.second + 1 << "\n";
            makeMove(bestMove.first, bestMove.second, player2);
        } else {
            cout << "У ИИ нет допустимых ходов!\n";
        }
        
        // Обновляем графику после хода ИИ
    }

    //Считывание хода человека
    void getHumanMove(int player) {
        if (graphicsMode) {
            // В графическом режиме ждем клика мыши через callback
            if (vsAI) {
                cout << "Кликните на подсвеченную клетку, чтобы сделать ход...\n";
            } else {
                cout << "Игрок " << (player == BLACK ? "1 (Черные)" : "2 (Белые)") 
                     << ", кликните на подсвеченную клетку...\n";
            }
            
            waitingForHumanMove = true;
            
            // Ждем, пока пользователь сделает ход через графический callback
            while (waitingForHumanMove && !gameOver && graphics.isWindowOpen()) {
                updateGraphics();
                std::this_thread::sleep_for(std::chrono::milliseconds(16)); // ~60 FPS
                
                // Проверяем закрытие окна
                if (!graphics.isWindowOpen()) {
                    gameOver = true;
                    return;
                }
            }
            return;
        } else {
            // Консольный режим: традиционный ввод
            string input;
            int row, col;

            while (true) {
                if (vsAI) {
                    cout << "Введите ваш ход (пример: A1 или a1): ";
                } else {
                    cout << "Игрок " << (player == BLACK ? "1 (Черные)" : "2 (Белые)") 
                         << ", введите ваш ход (пример: A1): ";
                }
                
                cin >> input;

                if (input == "exit") {
                    gameOver = true;
                    return;
                }

                if (input.length() < 2) {
                    cout << "Неверный формат! Используйте формат вида A1\n";
                    continue;
                }

                // Преобразуем букву в номер строки
                row = toupper(input[0]) - 'A';
                // Преобразуем цифру в номер столбца
                col = input[1] - '1';

                if (row >= 0 && row < BOARD_SIZE && col >= 0 && col < BOARD_SIZE) {
                    if (isValidMove(row, col, player)) {
                        makeMove(row, col, player);
                        break;
                    } else {
                        cout << "Неверный ход! Эта клетка недоступна.\n";
                    }
                } else {
                    cout << "Неверные координаты! Используйте A-H для строк и 1-8 для столбцов.\n";
                }
            }
        }
    }

    //Подсчёт количества шашек
    void countPieces(int& blackCount, int& whiteCount) {
        blackCount = 0;
        whiteCount = 0;
        
        for (int i = 0; i < BOARD_SIZE; i++) {
            for (int j = 0; j < BOARD_SIZE; j++) {
                if (board[i][j] == BLACK) blackCount++;
                else if (board[i][j] == WHITE) whiteCount++;
            }
        }
    }

    //Вывод исхода игры
    void printResult() {
        int blackCount, whiteCount;
        countPieces(blackCount, whiteCount);

        cout << "\n=== ФИНАЛЬНЫЙ РЕЗУЛЬТАТ ===\n";
        cout << "Черные (1): " << blackCount << " фишек\n";
        cout << "Белые (2): " << whiteCount << " фишек\n";

        if (blackCount > whiteCount) {
            cout << "ЧЕРНЫЕ ВЫИГРАЛИ!\n";
            if (vsAI) {
                cout << "Поздравляем! Вы победили ИИ!\n";
            } else {
                cout << "Поздравляем Игрока 1 (Черные) с победой!\n";
            }
        } else if (whiteCount > blackCount) {
            cout << "БЕЛЫЕ ВЫИГРАЛИ!\n";
            if (vsAI) {
                cout << "ИИ победил!\n";
            } else {
                cout << "Поздравляем Игрока 2 (Белые) с победой!\n";
            }
        } else {
            cout << "НИЧЬЯ!\n";
        }
    }

    void updateGameState() {
        // Проверка, есть ли допустимые ходы у текущего игрока
        vector<pair<int, int>> currentMoves = getValidMoves(currentPlayer);
        
        if (currentMoves.empty()) {
            cout << "Игрок " << (currentPlayer == BLACK ? "Черные" : "Белые") << " не может сделать ход!\n";
            
            // Переход хода к следующему игроку
            currentPlayer = (currentPlayer == BLACK) ? WHITE : BLACK;
            
            // Проверка, есть ли ходы у следующего игрока
            vector<pair<int, int>> nextMoves = getValidMoves(currentPlayer);
            if (nextMoves.empty()) {
                gameOver = true;
                cout << "Игра окончена! Оба игрока не могут сделать ход.\n";
            }
        }
    }

    void play() {
        cout << "=== РЕВЕРСИ (Автор: Агеев Я. Б03-503) ===\n";
        
        // Выбор режима игры
        char modeChoice;
        char colorChoice;
        cout << "Выберите режим игры:\n";
        cout << "1 - Игра против ИИ\n";
        cout << "2 - Два игрока на одном компьютере\n";
        cout << "Ваш выбор (1 или 2): ";
        cin >> modeChoice;
        
        if (modeChoice == '2') {
            setGameMode(false); // Режим двух игроков
        } else {
            setGameMode(true); // Режим против ИИ
            cout << "Выберите ваш цвет:\n";
            cout << "1 - Черные\n";
            cout << "2 - Белые\n";
            cout << "Ваш выбор: (1 или 2): ";
            cin >> colorChoice;
            if(colorChoice == '2'){
                player1 = WHITE;
                player2 = BLACK;
            }
        }
        cout << "Выберите набор фигур:\n";
        cout << "1 - Классика\n";
        cout << "2 - Битва за авторские права\n";
        cout << "3 - Битва Физтех-школ\n";
        cout << "4 - Chicago Balls\n";
        cout << "Ваш выбор: (1, 2, 3, 4): ";
        cin >> modeChoice;

        if(modeChoice == '2'){
            graphics.blackPieceTexture.loadFromFile("bM_2.png");
            graphics.whitePieceTexture.loadFromFile("wM_2.png");
        }
        if(modeChoice == '3'){
            graphics.blackPieceTexture.loadFromFile("bM_3.png");
            graphics.whitePieceTexture.loadFromFile("wM_3.png");
        }
        if(modeChoice == '4'){
            graphics.blackPieceTexture.loadFromFile("bM_4.jpg");
            graphics.whitePieceTexture.loadFromFile("wM_4.jpg");
        }

        graphicsMode = true;
        
        cout << "- Кликайте на подсвеченные клетки, чтобы делать ходы\n";
        cout << "- Нажмите ESC для выхода\n";
        setupGraphicsCallback();
        
        cout << "\nПравила:\n";
        cout << "- Черные (1) ходят первыми\n";
        cout << "- Вы должны переворачивать фишки противника между своими фишками\n";
        
        // Выбор сложности ИИ (только в режиме против ИИ)
        if (vsAI) {
            int depth;
            cout << "\nВведите глубину поиска ИИ (1-30, рекомендуется 3): ";
            cin >> depth;
            setSearchDepth(max(1, min(30, depth)));
        } else {
            cout << "\nРежим двух игроков. Удачи обоим игрокам!\n";
        }

        // Начальный игрок - Черные
        currentPlayer = BLACK;
        
        // Начальное обновление графики
        if (graphicsMode) {
            updateGraphics();
        }

        while (!gameOver && (!graphicsMode || graphics.isWindowOpen())) {
            if (!graphicsMode) {
                printBoard();
            }
            
            updateGameState();
            
            if (gameOver) break;
            
            if (vsAI) {
                // Режим против ИИ
                if (currentPlayer == player1) { // Человек (Черные)
                    getHumanMove(player1);
                    if (gameOver) break;
                    
                    updateGameState();
                    if (gameOver) break;
                    
                    if (currentPlayer == player1) {
                        continue;
                    }
                }
                
                if (currentPlayer == player2) { // ИИ (Белые)
                    makeAIMove();
                    updateGraphics();
                    if (gameOver) break;
                    
                    updateGameState();
                    if (gameOver) break;
                    
                    currentPlayer = player1; // Переключаем обратно на человека
                }
            } else {
                // Режим двух игроков
                getHumanMove(currentPlayer);
                if (gameOver) break;
                
                updateGameState();
                if (gameOver) break;
            }
            
            if (graphicsMode) {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
        }

        // Показываем финальный результат
        printResult();
        
        // Оставляем окно открытым в графическом режиме для просмотра результата
        if (graphicsMode) {
            cout << "\nФинальное состояние доски отображено в окне. Нажмите ESC или закройте окно для выхода.\n";
            updateGraphics();
            while (graphics.isWindowOpen()) {
                graphics.handleEvents();
                graphics.render();
                std::this_thread::sleep_for(std::chrono::milliseconds(16));
            }
            cout << "Размер объекта vector: " << sizeof(board) << " байт" << endl;
            cout << "Общая память: " << sizeof(board) + board.capacity() * sizeof(int) << endl;
        }
    }
};

int main() {
    ReversiGame game;
    game.play();
    return 0;
}