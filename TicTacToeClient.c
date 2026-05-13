#include "raylib.h"
#include <mosquitto.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

char clientBoard[3][3] = {
    {' ', ' ', ' '},
    {' ', ' ', ' '},
    {' ', ' ', ' '}
};

int gameMode = 1;

void DrawX(int centerX, int centerY, Color color) {
    DrawLine(centerX - 40, centerY - 40, centerX + 40, centerY + 40, color);
    DrawLine(centerX - 40, centerY + 40, centerX + 40, centerY - 40, color);
}

void callback(struct mosquitto *mosq, void *obj, const struct mosquitto_message *msg) {
    if (strcmp(msg->topic, "tictactoe/board") == 0) {
        char hostBoard[10] = "";
        strcpy(hostBoard, (char *)msg->payload);
        clientBoard[0][0] = hostBoard[0];
        clientBoard[0][1] = hostBoard[1];
        clientBoard[0][2] = hostBoard[2];
        clientBoard[1][0] = hostBoard[3];
        clientBoard[1][1] = hostBoard[4];
        clientBoard[1][2] = hostBoard[5];
        clientBoard[2][0] = hostBoard[6];
        clientBoard[2][1] = hostBoard[7];
        clientBoard[2][2] = hostBoard[8];
    } else if (strcmp(msg->topic, "tictactoe/modealert") == 0) {
        if (strcmp((char *)msg->payload, "1") == 0) {
            gameMode = 1;
        } else {
            gameMode = 2;
        }
    }
}

void on_connect(struct mosquitto *mosq, void *obj, int rc) {
    mosquitto_subscribe(mosq, NULL, "tictactoe/board", 0);
    mosquitto_subscribe(mosq, NULL, "tictactoe/winner", 0);
    mosquitto_subscribe(mosq, NULL, "tictactoe/modealert", 0);
    mosquitto_publish(mosq, NULL, "tictactoe/refresh", 2, "0", 0, false);
}

int main() {
    InitWindow(0, 0, "Tic Tac Toe");

    struct mosquitto *mosq = mosquitto_new("tictactoe_client", true, NULL);
    mosquitto_lib_init();

    mosquitto_message_callback_set(mosq, callback);
    mosquitto_connect_callback_set(mosq, on_connect);
    bool connected = false;

    mosquitto_loop_start(mosq);

    char hostName[31] = "\0";
    int letterCount = 0;
    Rectangle hostInput = { 800/2.0f - 100, 180, 450, 50 };
    bool mouseOnText = false;

    Rectangle gameBoard = { 350, 400, 300, 300 };
    bool mouseOnBoard = false;

    Rectangle modeButton = { 400, 250, 200, 100 };

    while (!WindowShouldClose()) {
        if (CheckCollisionPointRec(GetMousePosition(), hostInput)) {
            mouseOnText = true;
        } else {
            mouseOnText = false;
        }

        if (CheckCollisionPointRec(GetMousePosition(), gameBoard)) {
            mouseOnBoard = true;
        } else {
            mouseOnBoard = false;
        }

        if (mouseOnText) {
            SetMouseCursor(MOUSE_CURSOR_IBEAM);

            int key = GetCharPressed();
            while (key > 0) {
                if ((key >= 32) && (key <= 125) && (letterCount < 31)) {
                    hostName[letterCount] = (char)key;
                    hostName[letterCount+1] = '\0';
                    letterCount++;
                }
                key = GetCharPressed();
            }

            if (IsKeyPressed(KEY_BACKSPACE)) {
                letterCount--;
                if (letterCount < 0) {
                    letterCount = 0;
                }
                hostName[letterCount] = '\0';
            }

            if (IsKeyPressed(KEY_ENTER) && !connected) {
                mosquitto_connect(mosq, hostName, 1883, 60);
                connected = true;
                mosquitto_subscribe(mosq, NULL, "tictactoe/board", 0);
                mosquitto_subscribe(mosq, NULL, "tictactoe/winner", 0);
                mosquitto_subscribe(mosq, NULL, "tictactoe/modealert", 0);
            }
        } else {
            SetMouseCursor(MOUSE_CURSOR_DEFAULT);
            if (mouseOnBoard) {
                SetMouseCursor(MOUSE_CURSOR_CROSSHAIR);
                int key = GetCharPressed();
                while (key > 0) {
                    if ((key >= 49) && (key <= 57) && connected) {
                        switch (key) {
                            case '1':
                            mosquitto_publish(mosq, NULL, "tictactoe/moves", 4, "O00", 0, false);
                            //played = true;
                            break;
                            case '2':
                            mosquitto_publish(mosq, NULL, "tictactoe/moves", 4, "O01", 0, false);
                            //played = true;
                            break;
                            case '3':
                            mosquitto_publish(mosq, NULL, "tictactoe/moves", 4, "O02", 0, false);
                            //played = true;
                            break;
                            case '4':
                            mosquitto_publish(mosq, NULL, "tictactoe/moves", 4, "O10", 0, false);
                            //played = true;
                            break;
                            case '5':
                            mosquitto_publish(mosq, NULL, "tictactoe/moves", 4, "O11", 0, false);
                            //played = true;
                            break;
                            case '6':
                            mosquitto_publish(mosq, NULL, "tictactoe/moves", 4, "O12", 0, false);
                            //played = true;
                            break;
                            case '7':
                            mosquitto_publish(mosq, NULL, "tictactoe/moves", 4, "O20", 0, false);
                            //played = true;
                            break;
                            case '8':
                            mosquitto_publish(mosq, NULL, "tictactoe/moves", 4, "O21", 0, false);
                            //played = true;
                            break;
                            case '9':
                            mosquitto_publish(mosq, NULL, "tictactoe/moves", 4, "O22", 0, false);
                            //played = true;
                            break;
                            default:
                            break;
                        }
                    }
                    key = GetCharPressed();
                }
            }
        }

        if (CheckCollisionPointRec(GetMousePosition(), modeButton)) {
            if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON)) {
                if (gameMode == 1) {
                    mosquitto_publish(mosq, NULL, "tictactoe/togglebot", 2, "0", 0, false);
                } else {
                    mosquitto_publish(mosq, NULL, "tictactoe/togglebot", 2, "1", 0, false);
                }
            }
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);

        DrawRectangleRec(hostInput, LIGHTGRAY);
        if (mouseOnText) {
            DrawRectangleLines((int)hostInput.x, (int)hostInput.y, (int)hostInput.width, (int)hostInput.height, RED);
        } else {
            DrawRectangleLines((int)hostInput.x, (int)hostInput.y, (int)hostInput.width, (int)hostInput.height, DARKGRAY);
        }

        DrawRectangleRec(modeButton, BLUE);
        if (gameMode == 1) {
            DrawText("1 Player", (int)modeButton.x, (int)modeButton.y + (modeButton.height / 4), 40, BLACK);
        } else if (gameMode == 2) {
            DrawText("2 Player", (int)modeButton.x, (int)modeButton.y + (modeButton.height / 4), 40, BLACK);
        }

        //debug
        //DrawRectangleLines((int)gameBoard.x, (int)gameBoard.y, (int)gameBoard.width, (int)gameBoard.height, DARKGRAY);

        DrawText(hostName, (int)hostInput.x + 5, (int)hostInput.y + 8, 40, BLACK);

        DrawLine(350, 500, 650, 500, BLACK);
        DrawLine(350, 600, 650, 600, BLACK);
        DrawLine(450, 400, 450, 700, BLACK);
        DrawLine(550, 400, 550, 700, BLACK);
        for (int r = 0; r < 3; r++) {
            for (int c = 0; c < 3; c++) {
                if (clientBoard[r][c] == 'X') {
                    DrawX(400 + (c * 100), 450 + (r * 100), BLUE);
                } else if (clientBoard[r][c] == 'O') {
                    DrawCircleLines(400 + (c * 100), 450 + (r * 100), 40.0f, RED);
                }
            }
        }
        EndDrawing();
    }
    
    CloseWindow();
}