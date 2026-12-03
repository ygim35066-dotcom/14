//
//  smm_object.h
//  SMMarble object
//
//  Created by Juyeop Kim on 2023/11/05.
//

#ifndef smm_object_h
#define smm_object_h

#define MAX_NODETYPE    7
#define MAX_GRADE       9

/* object type :
    board node,
    card (food / festival),
    grade
*/
typedef enum {
    smmObjType_board = 0,
    smmObjType_card,
    smmObjType_grade
} smmObjType_e;

/* node type :
    lecture,
    restaurant,
    laboratory,
    home,
    gotoLab,
    foodChance,
    festival
*/
typedef enum {
    SMMNODE_TYPE_LECTURE = 0,
    SMMNODE_TYPE_RESTAURANT,
    SMMNODE_TYPE_LABORATORY,
    SMMNODE_TYPE_HOME,
    SMMNODE_TYPE_GOTOLAB,
    SMMNODE_TYPE_FOODCHANCE,
    SMMNODE_TYPE_FESTIVAL
} smmNode_e;

/* grade :
    A+,
    A0,
    A-,
    B+,
    B0,
    B-,
    C+,
    C0,
    C-
*/
typedef enum {
    SMMGRADE_A_PLUS = 0,
    SMMGRADE_A0,
    SMMGRADE_A_MINUS,
    SMMGRADE_B_PLUS,
    SMMGRADE_B0,
    SMMGRADE_B_MINUS,
    SMMGRADE_C_PLUS,
    SMMGRADE_C0,
    SMMGRADE_C_MINUS
} smmGrade_e;

//object generation
void* smmObj_genObject(char* name, smmObjType_e objType, int type, int credit, int energy, smmGrade_e grade);

//member retrieving
char* smmObj_getObjectName(void* obj);
int smmObj_getObjectType(void* obj);
int smmObj_getObjectCredit(void* obj);
int smmObj_getObjectEnergy(void* obj);
smmGrade_e smmObj_getObjectGrade(void* obj);

//element to string
char* smmObj_getNodeName(smmNode_e type);
char* smmObj_getGradeName(smmGrade_e grade);

#endif /* smm_object_h */
