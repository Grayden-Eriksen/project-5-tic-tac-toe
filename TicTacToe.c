#include <stdio.h>
#include <mosquitto.h>
#include <string.h>
#include <stdlib.h>

char toPlay = 'X';
int useBot = 1;

char board[3][3] = {
    {' ', ' ', ' '},
    {' ', ' ', ' '},
    {' ', ' ', ' '}
};

int makeMove(char player, int x, int y) {
    if (player == toPlay && board[x][y] == ' ') {
        board[x][y] = player;
        toPlay = toPlay == 'X' ? 'O' : 'X';
        return 1;
    } else {
        return 0;
    }
}

int hasWon(char player) {
    return (
        (board[0][0] == player && board[0][1] == player && board[0][2] == player) ||
        (board[1][0] == player && board[1][1] == player && board[1][2] == player) ||
        (board[2][0] == player && board[2][1] == player && board[2][2] == player) ||
        (board[0][0] == player && board[1][0] == player && board[2][0] == player) ||
        (board[0][1] == player && board[1][1] == player && board[2][1] == player) ||
        (board[0][2] == player && board[1][2] == player && board[2][2] == player) ||
        (board[0][0] == player && board[1][1] == player && board[2][2] == player) ||
        (board[2][0] == player && board[1][1] == player && board[0][2] == player)
    ) ? 1 : 0;
}

int boardFull() {
    int full = 1;
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            if (board[r][c] == ' ') {
                full = 0;
            }
        }
    }
    return full;
}

int gameOver() {
    return (hasWon('X') || hasWon('O') || boardFull()) ? 1 : 0;
}

void printBoard() {
    printf("%c|%c|%c\n%c|%c|%c\n%c|%c|%c\n", board[0][0], board[0][1], board[0][2], board[1][0], board[1][1], board[1][2], board[2][0], board[2][1], board[2][2]);
}

void newGame() {
    for (int r = 0; r < 3; r++) {
        for (int c = 0; c < 3; c++) {
            board[r][c] = ' ';
        }
    }
    toPlay = 'X';
}

void publishBoard(struct mosquitto *mosq) {
    char stringBoard[10] = "";
    int count = 0;
    for (int x = 0; x < 3; x++) {
        for (int y = 0; y < 3; y++) {
            stringBoard[count] = board[x][y];
            count++;
        }
    }
    stringBoard[10] = '\0';
    mosquitto_publish(mosq, NULL, "tictactoe/board", 10, stringBoard, 0, false);
}

void callback(struct mosquitto *mosq, void *obj, const struct mosquitto_message *msg) {
    if (strcmp(msg->topic, "tictactoe/moves") == 0) {
        printf("Game Progress:\n");
        char moveRequest[3] = "";
        strcpy(moveRequest, (char *)msg->payload);
        int res = makeMove(moveRequest[0], moveRequest[1] - '0', moveRequest[2] - '0');
        if (res == 1) {
            publishBoard(mosq);
            printBoard();
            printf("Next Move: %c\n", toPlay);
        } else {
            printf("Invalid move\n");
        }
    } else if (strcmp(msg->topic, "tictactoe/board") == 0) {
        if (gameOver()) {
            if (hasWon('X')) {
                mosquitto_publish(mosq, NULL, "tictactoe/winner", 2, "X", 0, false);
            } else if (hasWon('Y')) {
                mosquitto_publish(mosq, NULL, "tictactoe/winner", 2, "Y", 0, false);
            } else {
                mosquitto_publish(mosq, NULL, "tictactoe/winner", 2, "D", 0, false);
            }
        }
    } else if (strcmp(msg->topic, "tictactoe/winner") == 0) {
        printf("Winner broadcast, clearing board...\n");
        newGame();
        printBoard();
        printf("Next Move: %c\n", toPlay);
    } else if (strcmp(msg->topic, "tictactoe/random") == 0 && useBot == 1 && toPlay == 'X' && !gameOver()) {
        char randomMove[3] = "";
        strcpy(randomMove, (char *)msg->payload);
        mosquitto_publish(mosq, NULL, "tictactoe/moves", 4, randomMove, 0, false);
    } else if (strcmp(msg->topic, "tictactoe/togglebot") == 0) {
        if (strcmp((char *)msg->payload, "1") == 0) {
            useBot = 1;
            newGame();
            publishBoard(mosq);
            mosquitto_publish(mosq, NULL, "tictactoe/modealert", 2, "1", 0, false);
            printf("1 player mode\n");
        } else {
            useBot = 0;
            newGame();
            publishBoard(mosq);
            mosquitto_publish(mosq, NULL, "tictactoe/modealert", 2, "2", 0, false);
            printf("2 player mode\n");
        }
    } else if (strcmp(msg->topic, "tictactoe/refresh") == 0) {
        publishBoard(mosq);
    }
}

int main() {
    struct mosquitto *mosq = mosquitto_new("tictactoe_game", true, NULL);
    mosquitto_lib_init();

    mosquitto_message_callback_set(mosq, callback);

    printf("Connecting to GCP...\n");
    mosquitto_connect(mosq, "localhost", 1883, 60);
    mosquitto_subscribe(mosq, NULL, "tictactoe/moves", 0);
    mosquitto_subscribe(mosq, NULL, "tictactoe/board", 0);
    mosquitto_subscribe(mosq, NULL, "tictactoe/winner", 0);
    mosquitto_subscribe(mosq, NULL, "tictactoe/random", 0);
    mosquitto_subscribe(mosq, NULL, "tictactoe/togglebot", 0);
    printf("Successfully subscribed to topic(s)\n");
    //printf("Play against bot? (Y/N):\n");
    /*char c;
    do {
        c = getchar();
        if (c == 'Y') {
            useBot = 1;
        }
    } while (c != 'Y' || c != 'N');*/
    //useBot = 1;
    mosquitto_loop_forever(mosq, -1, 1);

    return 0;
}