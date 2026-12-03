//
//  smm_object.c
//  SMMarble
//
//  Created by Juyeop Kim on 2023/11/05.
//

#include "smm_common.h"
#include "smm_object.h"
#include <string.h>

static char smmNodeName[MAX_NODETYPE][MAX_CHARNAME] = {
    "lecture",
    "restaurant",
    "laboratory",
    "home",
    "gotoLab",
    "foodChance",
    "festival"
};

static char smmGradeName[MAX_GRADE][MAX_CHARNAME] = {
    "A+",
    "A0",
    "A-",
    "B+",
    "B0",
    "B-",
    "C+",
    "C0",
    "C-"
};

static char smmUnknownName[] = "unknown";

typedef struct smmObject {
    char name[MAX_CHARNAME];
    smmObjType_e objType;
    int type;
    int credit;
    int energy;
    smmGrade_e grade;
} smmObject_t;


//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade)
{
    smmObject_t* ptr;

    if (name == NULL)
        return NULL;

    ptr = (smmObject_t*)malloc(sizeof(smmObject_t));
    if (ptr == NULL)
        return NULL;

    strncpy(ptr->name, name, MAX_CHARNAME - 1);
    ptr->name[MAX_CHARNAME - 1] = '\0';
    ptr->objType = objType;
    ptr->type = type;
    ptr->credit = credit;
    ptr->energy = energy;
    ptr->grade = grade;

    return (void*)ptr;
}


//member retrieving
char* smmObj_getObjectName(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    if (ptr == NULL)
        return NULL;
    return ptr->name;
}

int smmObj_getObjectType(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    if (ptr == NULL)
        return -1;
    return ptr->type;
}

int smmObj_getObjectCredit(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    if (ptr == NULL)
        return 0;
    return ptr->credit;
}

int smmObj_getObjectEnergy(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    if (ptr == NULL)
        return 0;
    return ptr->energy;
}

smmGrade_e smmObj_getObjectGrade(void* obj)
{
    smmObject_t* ptr = (smmObject_t*)obj;
    if (ptr == NULL)
        return SMMGRADE_C_MINUS;
    return ptr->grade;
}


//element to string
char* smmObj_getNodeName(smmNode_e type)
{
    if ((int)type < 0 || (int)type >= MAX_NODETYPE)
        return smmUnknownName;
    return smmNodeName[type];
}

char* smmObj_getGradeName(smmGrade_e grade)
{
    if ((int)grade < 0 || (int)grade >= MAX_GRADE)
        return smmUnknownName;
    return smmGradeName[grade];
}
