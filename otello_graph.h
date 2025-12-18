// otello_graph.h
#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <SFML/Graphics.hpp>
#include <array>
#include <iostream>
#include <functional>

class Graphics {
private:
    sf::RenderWindow window;
    
    // Текстуры и спрайты
    
    sf::Sprite boardSprite;
    
    // Игровая доска (0 - пусто, 1 - черные, 2 - белые)
    std::array<std::array<int, 8>, 8> board;
    
    // Размеры
    float cellSize;
    const int boardSize = 8;
    
    // Функция обратного вызова для обработки ходов
    std::function<void(int, int)> moveCallback;
    
    // Параметры отображения
    bool showValidMoves;
    std::vector<std::pair<int, int>> validMoves;
    int currentPlayer;

public:
    sf::Texture boardTexture;
    sf::Texture blackPieceTexture;
    sf::Texture whitePieceTexture;
    sf::Texture validMoveTexture;
    Graphics(int width = 800, int height = 800) 
        : window(sf::VideoMode(width, height), "Реверси, v.1.0"),
          showValidMoves(false),
          currentPlayer(1) {
        initializeGraphics();
    }

    void initializeGraphics() {
        // Загрузка текстур
        boardTexture.loadFromFile("blue2_64.jpg");
        boardSprite.setTexture(boardTexture);
        
        // Загрузка текстур фишек
        blackPieceTexture.loadFromFile("bM.png");
        whitePieceTexture.loadFromFile("wM.png");
        
        // Создание текстуры для допустимых ходов
        createValidMoveTexture();
        
        scaleBoard();
        initializeBoard();
    }

    void createValidMoveTexture() {
        sf::Image validImage;
        validImage.create(40, 40, sf::Color::Transparent);
        
        // Рисуем зеленый кружок для допустимых ходов
        int centerX = 20, centerY = 20, radius = 15;
        for (int x = 0; x < 40; x++) {
            for (int y = 0; y < 40; y++) {
                int dx = x - centerX;
                int dy = y - centerY;
                if (dx * dx + dy * dy <= radius * radius) {
                    validImage.setPixel(x, y, sf::Color(0, 255, 0, 75)); // Полупрозрачный зеленый
                }
            }
        }
        
        validMoveTexture.loadFromImage(validImage);
    }

    void scaleBoard() {
        float scaleX = window.getSize().x / boardSprite.getLocalBounds().width;
        float scaleY = window.getSize().y / boardSprite.getLocalBounds().height;
        boardSprite.setScale(scaleX, scaleY);
        
        cellSize = boardSprite.getGlobalBounds().width / boardSize;
    }

    void initializeBoard() {
        for (int i = 0; i < boardSize; i++) {
            for (int j = 0; j < boardSize; j++) {
                board[i][j] = 0;
            }
        }
    }

    sf::Vector2f getScreenPosition(int row, int col) {
        float x = col * cellSize + cellSize / 2;
        float y = row * cellSize + cellSize / 2;
        return sf::Vector2f(x, y);
    }

    void drawPieces() {
        for (int row = 0; row < boardSize; row++) {
            for (int col = 0; col < boardSize; col++) {
                if (board[row][col] != 0) {
                    sf::Sprite pieceSprite;
                    
                    if (board[row][col] == 1) {
                        pieceSprite.setTexture(blackPieceTexture);
                    } else {
                        pieceSprite.setTexture(whitePieceTexture);
                    }
                    
                    sf::FloatRect bounds = pieceSprite.getLocalBounds();
                    pieceSprite.setOrigin(bounds.width / 2, bounds.height / 2);
                    
                    sf::Vector2f pos = getScreenPosition(row, col);
                    pieceSprite.setPosition(pos);
                    
                    float pieceScale = cellSize * 0.8f / std::max(bounds.width, bounds.height);
                    pieceSprite.setScale(pieceScale, pieceScale);
                    
                    window.draw(pieceSprite);
                }
            }
        }
    }

    void drawValidMoves() {
        if (!showValidMoves) return;
        
        for (const auto& move : validMoves) {
            int row = move.first;
            int col = move.second;
            
            if (board[row][col] == 0) {
                sf::Sprite validSprite;
                validSprite.setTexture(validMoveTexture);
                
                sf::FloatRect bounds = validSprite.getLocalBounds();
                validSprite.setOrigin(bounds.width / 2, bounds.height / 2);
                
                sf::Vector2f pos = getScreenPosition(row, col);
                validSprite.setPosition(pos);
                
                float scale = cellSize * 0.3f / std::max(bounds.width, bounds.height);
                validSprite.setScale(scale, scale);
                
                window.draw(validSprite);
            }
        }
    }

    // Публичные методы для взаимодействия с игровой логикой
    void setBoard(const std::array<std::array<int, 8>, 8>& newBoard) {
        board = newBoard;
    }

    void setValidMoves(const std::vector<std::pair<int, int>>& moves) {
        validMoves = moves;
    }

    void setCurrentPlayer(int player) {
        currentPlayer = player;
    }

    void setMoveCallback(std::function<void(int, int)> callback) {
        moveCallback = callback;
    }

    void setShowValidMoves(bool show) {
        showValidMoves = show;
    }

    void handleMouseClick(int mouseX, int mouseY) {
        int col = static_cast<int>(mouseX / cellSize);
        int row = static_cast<int>(mouseY / cellSize);
        
        if (row >= 0 && row < boardSize && col >= 0 && col < boardSize) {
            if (moveCallback) {
                moveCallback(row, col);
            }
        }
    }

    void handleEvents() {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window.close();
            }
            
            if (event.type == sf::Event::MouseButtonPressed) {
                if (event.mouseButton.button == sf::Mouse::Left) {
                    handleMouseClick(event.mouseButton.x, event.mouseButton.y);
                }
            }
            
            // Обработка клавиш
            if (event.type == sf::Event::KeyPressed) {
                if (event.key.code == sf::Keyboard::Escape) {
                    window.close();
                }
            }
        }
    }

    void render() {
        window.clear(sf::Color::Black);
        window.draw(boardSprite);
        drawValidMoves();
        drawPieces();
        window.display();
    }

    bool isWindowOpen() const {
        return window.isOpen();
    }

    void closeWindow() {
        window.close();
    }
};

#endif // GRAPHICS_H