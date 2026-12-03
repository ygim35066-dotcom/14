//
//  main.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include <time.h>
#include <string.h>
#include "smm_object.h"
#include "smm_database.h"
#include "smm_common.h"

#define BOARDFILEPATH "marbleBoardConfig.txt"
#define FOODFILEPATH "marbleFoodConfig.txt"
#define FESTFILEPATH "marbleFestivalConfig.txt"

//board configuration parameters
static int board_nr;
static int food_nr;
static int festival_nr;

//player structure and variables
typedef struct player {
    int energy;
    int position;
    char name[MAX_CHARNAME];
    int accumCredit;
    int flag_graduate;
    int flag_experiment;
    int exp_threshold;
} player_t;

static player_t *cur_player;
static int player_nr;


//function prototypes
int isGraduated(void); //check if any player is graduated
void generatePlayers(int n, int initEnergy); //generate a new player
void printGrades(int player); //print grade history of the player
void goForward(int player, int step); //make player go "step" steps on the board (check if player is graduated)
void printPlayerStatus(void); //print all player status at the beginning of each turn
float calcAverageGrade(int player); //calculate average grade of the player
smmGrade_e takeLecture(int player, char *lectureName, int credit); //take the lecture (insert a grade of the player)
void* findGrade(int player, char *lectureName); //find the grade from the player's grade history


static void clearInputBuffer(void)
{
    int ch;
    while ((ch = getchar()) != '\n' && ch != EOF);
}


int isGraduated(void)
{
    int i;
    for (i = 0; i < player_nr; i++)
    {
        if (cur_player[i].flag_graduate == 1)
            return 1;
    }
    return 0;
}


void generatePlayers(int n, int initEnergy)
{
    int i;
    cur_player = (player_t*)malloc(n * sizeof(player_t));
    if (cur_player == NULL)
    {
        printf("[ERROR] failed to allocate memory for players.\n");
        exit(1);
    }

    for (i = 0; i < n; i++)
    {
        printf("Input player %d's name: ", i);
        if (scanf("%199s", cur_player[i].name) != 1)
            cur_player[i].name[0] = '\0';
        clearInputBuffer();

        cur_player[i].position = 0;
        cur_player[i].energy = initEnergy;
        cur_player[i].accumCredit = 0;
        cur_player[i].flag_graduate = 0;
        cur_player[i].flag_experiment = 0;
        cur_player[i].exp_threshold = 0;
    }
}


float calcAverageGrade(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);
    int totalCredit = 0;
    float totalPoint = 0.0f;
    static const float gradePoint[MAX_GRADE] = {
        4.3f, 4.0f, 3.7f,
        3.3f, 3.0f, 2.7f,
        2.3f, 2.0f, 1.7f
    };

    for (i = 0; i < len; i++)
    {
        void* gradeObj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        int credit = smmObj_getObjectCredit(gradeObj);
        smmGrade_e grade = smmObj_getObjectGrade(gradeObj);

        if ((int)grade >= 0 && (int)grade < MAX_GRADE)
        {
            totalCredit += credit;
            totalPoint += gradePoint[grade] * credit;
        }
    }

    if (totalCredit == 0)
        return 0.0f;

    return totalPoint / totalCredit;
}


void printGrades(int player)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    printf("\n--------------- %s's Grade History ---------------\n", cur_player[player].name);
    if (len == 0)
    {
        printf(" (No lecture taken yet)\n");
    }
    else
    {
        for (i = 0; i < len; i++)
        {
            void* gradeObj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
            printf(" - %-20s | credit: %2d | grade: %s\n",
                   smmObj_getObjectName(gradeObj),
                   smmObj_getObjectCredit(gradeObj),
                   smmObj_getGradeName(smmObj_getObjectGrade(gradeObj)));
        }
    }
    printf(" Average GPA: %.2f (Total Credit: %d)\n",
           calcAverageGrade(player), cur_player[player].accumCredit);
    printf("---------------------------------------------------\n\n");
}


void* findGrade(int player, char *lectureName)
{
    int i;
    int len = smmdb_len(LISTNO_OFFSET_GRADE + player);

    for (i = 0; i < len; i++)
    {
        void* gradeObj = smmdb_getData(LISTNO_OFFSET_GRADE + player, i);
        if (strcmp(smmObj_getObjectName(gradeObj), lectureName) == 0)
            return gradeObj;
    }

    return NULL;
}


smmGrade_e takeLecture(int player, char *lectureName, int credit)
{
    smmGrade_e grade = (smmGrade_e)(rand() % MAX_GRADE);
    void* gradeObj = smmObj_genObject(lectureName, smmObjType_grade, 0, credit, 0, grade);

    if (gradeObj == NULL)
    {
        printf("[ERROR] failed to allocate memory for grade object.\n");
        free(cur_player);
        exit(1);
    }

    smmdb_addTail(LISTNO_OFFSET_GRADE + player, gradeObj);
    return grade;
}


void goForward(int player, int step)
{
    int i;
    void* boardPtr;

    boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
    printf("%s goes from %s (step: %d)\n",
           cur_player[player].name,
           smmObj_getObjectName(boardPtr),
           step);

    for (i = 0; i < step; i++)
    {
        cur_player[player].position = (cur_player[player].position + 1) % board_nr;
        boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
        printf(" => %s\n", smmObj_getObjectName(boardPtr));

        //Passing or arriving at Home (index 0)
        if (cur_player[player].position == 0)
        {
            int homeEnergy = smmObj_getObjectEnergy(boardPtr);
            cur_player[player].energy += homeEnergy;
            printf(" -> Passed Home! Energy +%d (current energy: %d)\n",
                   homeEnergy, cur_player[player].energy);

            if (cur_player[player].accumCredit >= GRADUATE_CREDIT)
            {
                cur_player[player].flag_graduate = 1;
                printf(" -> %s reached Home with %d credits and GRADUATED!\n",
                       cur_player[player].name, cur_player[player].accumCredit);
                break;
            }
        }
    }
}


void printPlayerStatus(void)
{
    int i;
    printf("\n==================== PLAYER STATUS ====================\n");
    for (i = 0; i < player_nr; i++)
    {
        void* boardPtr = smmdb_getData(LISTNO_NODE, cur_player[i].position);
        printf("%s : credit %d, energy %d, position %s",
               cur_player[i].name,
               cur_player[i].accumCredit,
               cur_player[i].energy,
               smmObj_getObjectName(boardPtr));
        if (cur_player[i].flag_experiment == 1)
            printf(" [IN EXPERIMENT: need >= %d]", cur_player[i].exp_threshold);
        printf("\n");
    }
    printf("=======================================================\n");
}


int rolldie(int player)
{
    int c;
    while (1)
    {
        printf("%s's turn! Press any key to roll a die (press g to see grade): ", cur_player[player].name);
        c = getchar();
        if (c != '\n' && c != EOF)
            clearInputBuffer();

        if (c == 'g' || c == 'G')
            printGrades(player);
        else
            break;
    }

    return (rand() % MAX_DIE + 1);
}


//action code when a player stays at a node
void actionNode(int player)
{
    void* boardPtr = smmdb_getData(LISTNO_NODE, cur_player[player].position);
    int type = smmObj_getObjectType(boardPtr);
    char* name = smmObj_getObjectName(boardPtr);
    int credit = smmObj_getObjectCredit(boardPtr);
    int energy = smmObj_getObjectEnergy(boardPtr);

    printf(" -> Arrived at %s (%s)\n", name, smmObj_getNodeName((smmNode_e)type));

    switch (type)
    {
        case SMMNODE_TYPE_LECTURE:
        {
            char choice = 'd';
            if (findGrade(player, name) != NULL)
            {
                printf(" -> Already took %s!\n", name);
                break;
            }
            if (cur_player[player].energy < energy)
            {
                printf(" -> Not enough energy to take %s (need %d, current %d).\n",
                       name, energy, cur_player[player].energy);
                break;
            }

            printf(" -> Lecture %s (credit: %d, energy: %d). Join(j) or Drop(d)? ",
                   name, credit, energy);
            if (scanf(" %c", &choice) != 1)
                choice = 'd';
            clearInputBuffer();

            if (choice == 'j' || choice == 'J')
            {
                smmGrade_e grade;
                cur_player[player].energy -= energy;
                cur_player[player].accumCredit += credit;
                grade = takeLecture(player, name, credit);
                printf(" -> %s took %s! Grade: %s (credit: %d, energy: %d)\n",
                       cur_player[player].name, name, smmObj_getGradeName(grade),
                       cur_player[player].accumCredit, cur_player[player].energy);
            }
            else
            {
                printf(" -> Dropped %s.\n", name);
            }
            break;
        }

        case SMMNODE_TYPE_RESTAURANT:
        {
            cur_player[player].energy += energy;
            printf(" -> Recharged %d energy at %s! (current energy: %d)\n",
                   energy, name, cur_player[player].energy);
            break;
        }

        case SMMNODE_TYPE_LABORATORY:
        {
            printf(" -> Just visiting %s.\n", name);
            break;
        }

        case SMMNODE_TYPE_HOME:
        {
            //Home energy recharge is already handled in goForward() when stepping onto node 0
            break;
        }

        case SMMNODE_TYPE_GOTOLAB:
        {
            int i;
            int labIdx = cur_player[player].position;
            for (i = 0; i < board_nr; i++)
            {
                void* nodePtr = smmdb_getData(LISTNO_NODE, i);
                if (smmObj_getObjectType(nodePtr) == SMMNODE_TYPE_LABORATORY)
                {
                    labIdx = i;
                    break;
                }
            }

            cur_player[player].position = labIdx;
            cur_player[player].flag_experiment = 1;
            cur_player[player].exp_threshold = rand() % MAX_DIE + 1;
            printf(" -> Experiment time! Moved to %s. Need die >= %d to escape!\n",
                   smmObj_getObjectName(smmdb_getData(LISTNO_NODE, labIdx)),
                   cur_player[player].exp_threshold);
            break;
        }

        case SMMNODE_TYPE_FOODCHANCE:
        {
            int cardIdx = rand() % food_nr;
            void* foodPtr = smmdb_getData(LISTNO_FOODCARD, cardIdx);
            int foodEnergy = smmObj_getObjectEnergy(foodPtr);

            cur_player[player].energy += foodEnergy;
            printf(" -> Food Chance! Got [%s] (energy %+d -> current energy: %d)\n",
                   smmObj_getObjectName(foodPtr), foodEnergy, cur_player[player].energy);
            break;
        }

        case SMMNODE_TYPE_FESTIVAL:
        {
            int cardIdx = rand() % festival_nr;
            void* festPtr = smmdb_getData(LISTNO_FESTCARD, cardIdx);
            int ch;

            printf(" -> Festival Mission: %s\n", smmObj_getObjectName(festPtr));
            printf(" -> Press Enter after completing the mission...");
            ch = getchar();
            if (ch != '\n' && ch != EOF)
                clearInputBuffer();
            break;
        }

        default:
            break;
    }
}


int main(int argc, const char * argv[]) {

    FILE* fp;
    char name[MAX_CHARNAME];
    int type;
    int credit;
    int energy;
    int turn;
    int i;

    board_nr = 0;
    food_nr = 0;
    festival_nr = 0;

    srand((unsigned int)time(NULL));


    //1. import parameters ---------------------------------------------------------------------------------
    //1-1. boardConfig
    if ((fp = fopen(BOARDFILEPATH, "r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", BOARDFILEPATH);
        getchar();
        return -1;
    }

    printf("Reading board component......\n");
    while (fscanf(fp, "%199s %d %d %d", name, &type, &credit, &energy) == 4)
    {
        void *boardObj = smmObj_genObject(name, smmObjType_board, type, credit, energy, SMMGRADE_A_PLUS);
        if (boardObj == NULL)
        {
            printf("[ERROR] failed to allocate memory for board object.\n");
            fclose(fp);
            return -1;
        }
        smmdb_addTail(LISTNO_NODE, boardObj);
        board_nr++;
    }
    fclose(fp);
    printf("Total number of board nodes : %i\n", board_nr);

    for (i = 0; i < board_nr; i++)
    {
        void *boardObj = smmdb_getData(LISTNO_NODE, i);
        printf("node %2d : %s, %d(%s), credit %d, energy %d\n",
               i,
               smmObj_getObjectName(boardObj),
               smmObj_getObjectType(boardObj),
               smmObj_getNodeName((smmNode_e)smmObj_getObjectType(boardObj)),
               smmObj_getObjectCredit(boardObj),
               smmObj_getObjectEnergy(boardObj));
    }


    //1-2. food card config
    if ((fp = fopen(FOODFILEPATH, "r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FOODFILEPATH);
        return -1;
    }

    printf("\n\nReading food card component......\n");
    while (fscanf(fp, "%199s %d", name, &energy) == 2)
    {
        void *foodObj = smmObj_genObject(name, smmObjType_card, 0, 0, energy, SMMGRADE_A_PLUS);
        if (foodObj == NULL)
        {
            printf("[ERROR] failed to allocate memory for food card object.\n");
            fclose(fp);
            return -1;
        }
        smmdb_addTail(LISTNO_FOODCARD, foodObj);
        food_nr++;
    }
    fclose(fp);
    printf("Total number of food cards : %i\n", food_nr);


    //1-3. festival card config
    if ((fp = fopen(FESTFILEPATH, "r")) == NULL)
    {
        printf("[ERROR] failed to open %s. This file should be in the same directory of SMMarble.exe.\n", FESTFILEPATH);
        return -1;
    }

    printf("\n\nReading festival card component......\n");
    while (fscanf(fp, "%199s", name) == 1)
    {
        void *festObj = smmObj_genObject(name, smmObjType_card, 0, 0, 0, SMMGRADE_A_PLUS);
        if (festObj == NULL)
        {
            printf("[ERROR] failed to allocate memory for festival card object.\n");
            fclose(fp);
            return -1;
        }
        smmdb_addTail(LISTNO_FESTCARD, festObj);
        festival_nr++;
    }
    fclose(fp);
    printf("Total number of festival cards : %i\n", festival_nr);

    if (board_nr == 0 || food_nr == 0 || festival_nr == 0)
    {
        printf("[ERROR] configuration file is empty.\n");
        return -1;
    }


    //2. Player configuration ---------------------------------------------------------------------------------
    do
    {
        printf("\nInput player no. (1 ~ %d): ", MAX_PLAYER);
        if (scanf("%d", &player_nr) != 1)
            player_nr = 0;
        clearInputBuffer();
    }
    while (player_nr <= 0 || player_nr > MAX_PLAYER);

    generatePlayers(player_nr, smmObj_getObjectEnergy(smmdb_getData(LISTNO_NODE, 0)));


    //3. SM Marble game starts ---------------------------------------------------------------------------------
    turn = 0;
    while (!isGraduated())
    {
        int die_result;

        //4-1. initial printing
        printPlayerStatus();

        //4-2. die rolling (if not in experiment)
        if (cur_player[turn].flag_experiment == 1)
        {
            void* labPtr = smmdb_getData(LISTNO_NODE, cur_player[turn].position);
            printf(" -> %s is in experiment at %s (need >= %d)\n",
                   cur_player[turn].name,
                   smmObj_getObjectName(labPtr),
                   cur_player[turn].exp_threshold);

            die_result = rolldie(turn);
            cur_player[turn].energy -= smmObj_getObjectEnergy(labPtr);
            printf(" -> Rolled %d! (energy -%d -> current energy: %d)\n",
                   die_result, smmObj_getObjectEnergy(labPtr), cur_player[turn].energy);

            if (die_result >= cur_player[turn].exp_threshold)
            {
                cur_player[turn].flag_experiment = 0;
                printf(" -> Experiment succeeded! %s can move on the next turn.\n",
                       cur_player[turn].name);
            }
            else
            {
                printf(" -> Experiment failed! %s stays in the laboratory.\n",
                       cur_player[turn].name);
            }
        }
        else
        {
            die_result = rolldie(turn);
            printf(" -> %s rolled %d!\n", cur_player[turn].name, die_result);

            //4-3. go forward
            goForward(turn, die_result);

            //4-4. take action at the destination node of the board
            if (!cur_player[turn].flag_graduate)
                actionNode(turn);
        }

        //4-5. next turn
        turn = (turn + 1) % player_nr;
    }

    //5. Game Over & Print Winner's Grade ---------------------------------------------------------------------
    printf("\n==================== GAME OVER ====================\n");
    for (i = 0; i < player_nr; i++)
    {
        if (cur_player[i].flag_graduate == 1)
        {
            printf("Congratulations! Winner is %s!\n", cur_player[i].name);
            printGrades(i);
            break;
        }
    }

    free(cur_player);
    return 0;
}
