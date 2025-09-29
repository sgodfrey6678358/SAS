/*

    Problem:
    Different data base engines have different definitions for string manipulation 
    functions such as getting a substring for example. Supposing that DBMS1 uses 
    substr, DBMS2 uses substring, and DBMS3 uses sbstr, can you write a function 
    using C that would take a query and the DBMS as a parameter and rebuild the 
    query using the adequate function for that particular engine?

    Assumptions:
    Strings passed into the function are not constant and are of size
    MAX_SQL_CMD_LEN or larger.
    

*/

#include <stdio.h>
#include <ctype.h>
#include <string.h>



#define MAX_SQL_CMD_LEN 100

enum DBMS_Type { 
    DBMS1, 
    DBMS2, 
    DBMS3, 
    MAX_DBMS_Type
};

enum SQLCommandType { 
    SELECT, 
    SUBSTRING, 
    DELETE, 
    MAX_SQL_CMD_TYPE 
};


#define UNKNOWN_SQL_CMD_TYPE MAX_SQL_CMD_TYPE

// Assume these are the expected SQL commands received to
// translate to the correct DBMS.  They are in the same
// order as SQLCommandType.
const char *SQLCommandTypeString[MAX_SQL_CMD_TYPE] = {
    "SELECT",
    "SUBSTRING",
    "DELETE"
};

// Mapping of the SQL Commands to the correct command for each
// DBMS.
//  
// NOTE: Using a multi-deminsional array was chosen instead
//    of having a large if/else or switch/case since updating
//    the table and seeing the values is easier this way.
//    It is also faster execution-wise.  The only downside
//    is that as an array, the code should prevent out of bounds
//    indexing.
const char *sqlCommandMap[MAX_DBMS_Type][MAX_SQL_CMD_TYPE] = {
   { "select1", "substr",    "delete1" },   // DBMS1
   { "select2", "substring", "delete2" },   // DBMS2
   { "select3", "sbstr",     "delete3" },   // DBMS3
};


// Instead of directly accessing sqlCommandMap, use a function
// that verifies the indexes are not out of bounds.  Index cannot
// be negative.
const char *lookupDbsSqlCommand(unsigned int cmd, unsigned int dbms)
{
    // Range check to make sure cmd and dbms are valid
    if ((cmd < MAX_SQL_CMD_TYPE) && (dbms < MAX_DBMS_Type))
        return sqlCommandMap[dbms][cmd];
    else
        return NULL;
}

// Convert string to upper case.  This is passed a local 
// character array so there is no NULL check verification.
void convertToUpper(char *str, int len)
{
    for (int i = 0; i < len; ++i)
        str[i] = toupper(str[i]);
}

// Compare the SQL command against the list of SQL Command
// input strings to determine the command type.
int findSQLCommandType(const char *cmd)
{
    for (int i = 0; i < MAX_SQL_CMD_TYPE; ++i)
    {
        if (strcmp(SQLCommandTypeString[i], cmd) == 0)
            return i;
    }

    printf("ERROR: failed to find SQLCommandType\n");
    return UNKNOWN_SQL_CMD_TYPE;
}



// Takes the DBMS and string, of size MAX_SQL_CMD_LEN, and return
// an updated query string using the correct DBMS command.  Returns
// a pointer to the original query string if successful, or NULL
// if not.
//
// If NULL is returned, then the original query string has not been
// modified.  Therefore, the code that called this function can still
// use the original query string if desired.
char *translateQuery(enum DBMS_Type dbms, char *cmd)
{
    // Should not happen, but do nothing if string passed in is NULL.
    if (!cmd)
        return NULL;
    else if (strlen(cmd) >= MAX_SQL_CMD_LEN)
    {
        printf("ERROR: Query length (%ld) >= MAX_SQL_CMD_LEN (%d)\n", strlen(cmd), MAX_SQL_CMD_LEN);
        return NULL;
    }

    // Declared variables after NULL check verification.
    int cmdType;
    const char *tmpPtr = cmd; // Use a temp pointer so the original is not modified
    char tempCmd[MAX_SQL_CMD_LEN+1];
    char tempParam[MAX_SQL_CMD_LEN+1];

    // Ignore white space, if any, before query string.
    while (isspace(*tmpPtr))
        tmpPtr++;

    int len = strlen(tmpPtr);

    // get cmd and rest of string by finding first SPACE.  strchrnul
    // is used instead of strchr since strchr can return NULL.  
    // strchrnul returns the NULL termination character if lookup fails.
    char *paramStart = strchrnul(tmpPtr, ' ');

    // Copy the command string, using pointer arithmatic to determine the string length.
    int tmpLen = paramStart-tmpPtr;

    // Store the orignal paramters and command.
    strcpy(tempParam, paramStart);
    strncpy(tempCmd, tmpPtr, tmpLen);
    tempCmd[tmpLen] = 0;

    // Convert to upper case here instead of in findSQLCommandType,
    // which should not modify the command.
    convertToUpper(tempCmd, tmpLen);
    
    int tmpType = findSQLCommandType(tempCmd);

    if (tmpType != UNKNOWN_SQL_CMD_TYPE)
    {
       const char *newCmd = lookupDbsSqlCommand(tmpType, dbms);

       // Make sure the new command is valid, and that the new
       // string length does not exceed the limit.
       if (newCmd && ((strlen(newCmd) + strlen(tempParam)) < MAX_SQL_CMD_LEN)) 
       {
           // Overwrite the query that was passed in with the new one.
           sprintf(cmd, "%s%s", newCmd, tempParam);
           return cmd;
       }
       else
       {
           printf("ERROR: New command length (%ld) is >= MAX_SQL_CMD_LEN (%d)\n", strlen(newCmd)+strlen(tempParam), MAX_SQL_CMD_LEN);
           return NULL;
       }
    }
    else
       return NULL;
}


void testQuery(const char *query)
{
    char sqlQuery[MAX_SQL_CMD_LEN+1];

    printf("Test query with command: [%s]\n", query);

    // Send the test commands for each DB type.
    for (int i = 0; i < MAX_DBMS_Type; ++i)
    {
        strncpy(sqlQuery, query, MAX_SQL_CMD_LEN);
        sqlQuery[MAX_SQL_CMD_LEN] = 0;

        if (translateQuery(i, sqlQuery))
            printf("DBMS(%d): new command : [%s]\n", i, sqlQuery);
        else
            printf("new command failed.  Original query string: [%s]\n", sqlQuery);
    }
    printf("---------------------\n\n\n");
}

int main()
{
    testQuery("delete delete-parms");
    testQuery("unknown parms");
    testQuery("substring substr-parms");
}
