#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <string.h>
#include <sqlext.h>


/*
** Define Some useful defines
*/
#if !defined (NULL)
#define NULL 0
#endif


/*
** function: ODBC_error
**
** Purpose: Display to stdout current ODBC Errors
**
** Arguments: henv _ ODBC Environment handle.
** hdbc - ODBC Connection Handle error generated on.
** hstmt - ODBC SQL Handle error generated on.
**
** Returns: void
**
*/
void ODBC_error (
   /* Get and print ODBC error messages */
   SQLHANDLE henv, /* ODBC Environment */
   SQLHANDLE hdbc, /* ODBC Connection Handle */
   SQLHANDLE hstmt) /* ODBC SQL Handle */
{
// sg: COMMENT:
// Why not use constant.  Per one documentation reference, it is a string of 5 
// chars terminated by a NULL character.  I saw another reference that mentioned
// the size was 10.
   UCHAR sqlstate[10];
// sg: COMMENT:
// documentation recommended to allocate SQL_MAX_MESSAGE_LENGTH+1, but I do 
// not see any issue with not doing so as long as the correct value was passed 
// to SQLError.
   UCHAR errmsg[SQL_MAX_MESSAGE_LENGTH];
   SQLINTEGER nativeerr;
   SQLSMALLINT actualmsglen;
   RETCODE rc;
loop:

// sg: COMMENT:
// SQLError is considered deprecated  in ODBC 1.0 standards.  It retrieves error 
// information.  However, for backwards compatability it is mapped to SQLGetDiagRec// in newer SQL server code.
   rc = SQLError(henv, hdbc, hstmt, (SQLCHAR*)sqlstate, &nativeerr, (SQLCHAR*)errmsg, SQL_MAX_MESSAGE_LENGTH - 1, &actualmsglen);

   if (rc == SQL_ERROR) {
      printf ("SQLError failed!\n");
      return;
   }
// sg: COMMENT:
// Must be from ODBC 2.x, since this was renamed to SQL_NO_DATA
// From what I noticed, SQL_SUCCESS will be returned if the call worked.  I
// am not sure when/if it would return SQL_NO_DATA_FOUND.  Should the 
// check be "rc == SQL_SUCCESS" instead?
   if (rc != SQL_NO_DATA_FOUND) {
      printf ("SQLSTATE = %s\n",sqlstate);
      printf ("NATIVE ERROR = %d\n",nativeerr);
      errmsg[actualmsglen] = '\0';
      printf ("MSG = %s\n\n",errmsg);
      goto loop;
   }
}


/*
** function: EnvClose
**
** Purpose: Frees environment and connection handles.
**
** Arguments: henv _ environment handle
** hdbc - connection to handle
*/
// sg:
// from: sql.h
// remove  SQLRETURN  SQL_API SQLDisconnect(SQLHDBC ConnectionHandle);
// remove  SQLRETURN  SQL_API SQLFreeHandle(SQLSMALLINT HandleType, SQLHANDLE Handle);
// from: sqltypes.h
//    typedef SQLHANDLE               SQLHDBC;

// sg: BUG:
//   This should also release hstmt.  I am not sure if the functions 
//   can be passed a NULL handle.  Per documentation, resources are 
//   only freed based on the reference count and handles cannot be 
//   free unless disconnect was called first.
//
//   should the return values not be checked?
void EnvClose(SQLHANDLE henv, SQLHANDLE hdbc)
{
   SQLDisconnect (hdbc);
   SQLFreeHandle (SQL_HANDLE_DBC, hdbc);
   SQLFreeHandle (SQL_HANDLE_ENV, henv);

// sg: COMMENT:
//    To ensure resources pointed to by handles are not used after the free,
//    shouldn't these variables be set to NULL?  This function is indeed called
//    at the end or in an error condition, but I would think it is good practice.
}


/*
** function: fgets_wrapper
**
** Purpose: Handles newline for fgets from stdin.
**
** Arguments: buffer _ character array ptr
** buflen - max characters
*/
char *fgets_wrapper(char *buffer, size_t buflen)
{
   if (fgets(buffer, buflen, stdin) != 0)
   {
      buffer[strcspn(buffer, "\n")] = '\0';
      return buffer;
   }
// sg: COMMENT:
//    Should probably null terminate the buffer, in case there
//    is an attempt to use it even if fgets failed.
   return 0;
}


/*
** Defines used by main program.
*/
#define PWD_LEN 32
#define UID_LEN 32
#define DSN_LEN 32
#define USAGE_MSG1 "Usage: %s \n"


/*
** Program: odbc demo
**
** Purpose: ODBC Demo routine.
*/
typedef struct
{
   UCHAR charCol1 [1024];
   // SQLLEN length1 ;
   long length1 ;
   short length2 ;
}DataInfoStruct ;

DataInfoStruct dataStruct[32] ;
DataInfoStruct dataStruct2[32] ;
DataInfoStruct dataStruct3[32] ;

int main(int argc, char * argv[])
{
// sg: COMMENT:
//   Good practice to assign these SQLHANDLE (pointers) to NULL.
//   Otherwise, if accessed before allocated the value is from the stack.
//   I do see via the documentation that the pointers are set to
//   NULL if SQLAllocHandle fails.
   SQLHANDLE hdbc;
   SQLHANDLE henv;
   SQLHANDLE hstmt;

   RETCODE rc;
   UCHAR uid[UID_LEN];
   UCHAR pwd[PWD_LEN];
// sg: COMMENT:
//    driver is read in via fgets, but never used other than being printed out.
//    second note, it is probably the first parameter to SQLConnect.
   UCHAR driver[DSN_LEN];
   UCHAR ver[32];
   SQLSMALLINT strLen;
   int i;

   uid[0] = 0;
   pwd[0] = 0;

   if (argc > 1) {
      printf(USAGE_MSG1, argv[0]);

      return(1);
   }

// sg: COMMENT:
//    return value of fgets_wrapper not checked.
   printf ("\nEnter the DSN : ") ;
   fgets_wrapper((char*)driver, DSN_LEN);
   printf ("\nEnter the UID : ") ;
   fgets_wrapper((char*)uid, UID_LEN);
   printf ("\nEnter the PWD : ") ;
   fgets_wrapper((char*)pwd, PWD_LEN);

// sg: BUG:
// The return value of fgets_wrapper was never checked, so the values printed
// below might be not what is expected.
   printf ("%s: will connect to data source '%s' as user '%s/%s'.\n", argv[0], driver, uid, pwd);

   rc = SQLAllocHandle (SQL_HANDLE_ENV, SQL_NULL_HANDLE, &henv);
   if ((rc != SQL_SUCCESS) && (rc != SQL_SUCCESS_WITH_INFO))
   {
      printf("Unable to allocate environment\n");
      exit(255);
   }

// sg: SELF NOTE
//    SQLRETURN  SQL_API SQLSetEnvAttr(SQLHENV EnvironmentHandle, SQLINTEGER Attribute, SQLPOINTER Value, SQLINTEGER StringLength);
//
//    SQL_IS_INTEGER is (-6), but SQLSetEnvAttr ignores this value as 
//    SQL_ATTR_ODBC_VERSION is an integer.  Therefore, SQL_IS_INTEGER
//    is probably more of a "comment".
   rc = SQLSetEnvAttr( henv, SQL_ATTR_ODBC_VERSION, (SQLPOINTER)SQL_OV_ODBC3, SQL_IS_INTEGER );

// sg: BUG:
//  rc is not checked, so it is possible to have a failure and still call 
//  SQLConnect.
//  Should return/exit if rc is not as expected.

// sg: BUG:
//    Missing the server name, or the "driver" variable.

// sg: SELF NOTE:
//   SQL_NTS is used as the NameLength, which is odd to me, but I see SQL_NTS
//   is also used in the example code I found so it must be understood.
   rc = SQLConnect (hdbc, (SQLCHAR*)uid, SQL_NTS, (SQLCHAR*)pwd, SQL_NTS);

// sg: SELF NOTE:
//    Below is the definition of SQLConnect
   /*
        SQLRETURN  SQL_API SQLConnect(SQLHDBC ConnectionHandle,
                                  SQLCHAR *ServerName,
                                  SQLSMALLINT NameLength1,
                                  SQLCHAR *UserName,
                                  SQLSMALLINT NameLength2,
                                  SQLCHAR *Authentication,
                                  SQLSMALLINT NameLength3);
   */

// sg: COMMENT:
//   SQL_SUCCESS_WITH_INFO means that there is additional error data that
//   can be displayed.  Should SQL_SUCCESS_WITH_INFO be handled differently?
   if ((rc != SQL_SUCCESS) && (rc != SQL_SUCCESS_WITH_INFO))
   {
      printf("SQLConnect: Failed...\n");
      ODBC_error (henv, hdbc, SQL_NULL_HSTMT);
      exit(255); /* Exit with failure */
   }


// sg: BUG:
//   The call to alloc hdbc is missing.  Should be something like:

/*
   rc = SQLAllocHandle (SQL_HANDLE_DBC, henv, &hdbc);
   if ((rc != SQL_SUCCESS) && (rc != SQL_SUCCESS_WITH_INFO)) {
      printf ("Unable to Allocate a SQLHANDLE:\n");
      ODBC_error (henv, hdbc, hstmt);
      EnvClose (henv, hdbc);
      exit (255);
   }
*/

   rc = SQLAllocHandle (SQL_HANDLE_STMT, hdbc, &hstmt);
   if ((rc != SQL_SUCCESS) && (rc != SQL_SUCCESS_WITH_INFO)) {

// sg: COMMENT:
//  My preference is to have a unique error or print message, for example
//  to indicate which handle failed to be allocated.  Alternatively, print
//    __FILE__ and __LINE__.
      printf ("Unable to Allocate a SQLHANDLE:\n");

// sg: COMMENT:
//     Since hstmt failed, it should have a NULL value value when returned 
//     from SQLAllocHandle. 
      ODBC_error (henv, hdbc, hstmt);
      EnvClose (henv, hdbc);
      exit (255);
   }

   rc = SQLGetInfo(hdbc, SQL_DRIVER_VER, (SQLPOINTER)ver, sizeof(ver), &strLen);

// sg: COMMENT:
//   SQLGetInfo can return: SQL_SUCCESS, SQL_SUCCESS_WITH_INFO, SQL_ERROR, or SQL_INVALID_HANDLE
//   Only SQL_SUCCESS_WITH_INFO and SQL_ERROR would have information
//   to be displayed by ODBC_error.  Should the checks be more explicit
//   for example "if SQL_SUCCESS_WITH_INFO or SQL_ERROR" then call ODBC_error?
   if ((rc != SQL_SUCCESS) && (rc != SQL_SUCCESS_WITH_INFO)) {
      printf ("SQLGetInfo has Failed. RC=%d\n", rc);
      ODBC_error (henv, hdbc, hstmt);

// sg: COMMENT:
//    Since there is no return or exit, and "ver" was probably not set,
//    then it should at least be initialized to something like "unknown"
//    instead of accessing the value in the printf below.
//    I do not know what issues there could be if the version cannot be 
//    retrieved, so I cannot speak to whether or not the program should exit
//    here.
   }
   
   printf("Driver version: %s\n", ver);

   printf("Calling SQLGetTypeInfo...\n");
   rc = SQLGetTypeInfo ((SQLHSTMT)hstmt, SQL_ALL_TYPES) ;

   if ((rc != SQL_SUCCESS) && (rc != SQL_SUCCESS_WITH_INFO)) {
      printf ("SQLGetTypeInfo has Failed. RC=%d\n", rc);
      ODBC_error (henv, hdbc, hstmt);
      EnvClose (henv, hdbc);
      exit (255);
   }

   rc = SQLBindCol (hstmt, 1, SQL_C_CHAR, &dataStruct[0].charCol1[0], (SDWORD)sizeof(dataStruct[0].charCol1), (SQLLEN*)&dataStruct[0].length1);

   if ((rc != SQL_SUCCESS) && (rc != SQL_SUCCESS_WITH_INFO)) {
      printf ("SQLBindCol(1) has Failed. RC=%d\n", rc);
      ODBC_error (henv, hdbc, hstmt);
      EnvClose (henv, hdbc);
      exit (255);
   }

   rc = SQLBindCol (hstmt, 4, SQL_C_CHAR, &dataStruct2[0].charCol1[0], (SDWORD)sizeof(dataStruct2[0].charCol1), (SQLLEN*)&dataStruct2[0].length1);

   if ((rc != SQL_SUCCESS) && (rc != SQL_SUCCESS_WITH_INFO)) {
      printf ("SQLBindCol(4) has Failed. RC=%d\n", rc);
      ODBC_error (henv, hdbc, hstmt);
      EnvClose (henv, hdbc);
      exit (255);
   }
   rc = SQLBindCol (hstmt, 5, SQL_C_CHAR, &dataStruct3[0].charCol1[0], (SDWORD)sizeof(dataStruct3[0].charCol1), (SQLLEN*)&dataStruct3[0].length1);

   if ((rc != SQL_SUCCESS) && (rc != SQL_SUCCESS_WITH_INFO)) {
      printf ("SQLBindCol(5) has Failed. RC=%d\n", rc);
      ODBC_error (henv, hdbc, hstmt);
      EnvClose (henv, hdbc);
      exit (255);
   }
   // Set to bogus
// sg: COMMENT:
//    Should probably use SQL_NULL_DATA, which is also -1, but more clear since
//   SQL_NULL_DATA is actually used later.
   dataStruct[0].length1 = -1;
   dataStruct2[0].length1 = -1;
   dataStruct3[0].length1 = -1;

   int count = 0;
   printf("Fetching result set...\n");

   // sg: SQLFetch can also return SQL_SUCCESS_WITH_INFO
   //   Also, "rc" is not saved
   while (SQLFetch (hstmt) == SQL_SUCCESS)
   {
      char* ptr;

      if (count == 0)
      {
         printf("LITERAL PREFIX\n");
// sg: COMMENT:
//    length1 is a long int, should use %ld instead of %d or %lld.
//     is type different depending on architecture?
         printf("indicator(d): %d\n", dataStruct2[0].length1);
         printf("indicator(lld): %lld\n", dataStruct2[0].length1);
// sg: COMMENT:
//    Hex is not displayed, print should be corrected.
         printf("indicator(hex): ");

         /* assign to char so we can dump out each byte */
         ptr = (char*)&dataStruct2[0].length1;

         for (i=0; i < 8; i++)
         {
            printf("%x", ptr[i]);
         }
         printf("\n");
// sg: COMMENT:
//    length1 is a long int, should use %ld instead of %d or %lld.
//     is type different depending on architecture?
         printf("%-32s\n\n", dataStruct2[0].length1 == SQL_NULL_DATA ? (UCHAR*)"NULL" : dataStruct2[0].charCol1);
         printf("LITERAL SUFFIX\n");
         printf("indicator(d): %d\n", dataStruct3[0].length1);
         printf("indicator(lld): %lld\n", dataStruct3[0].length1);
// sg: COMMENT:
//    Hex is not displayed, print should be corrected.
         printf("indicator(hex): ");

         /* assign to char so we can dump out each byte */
// sg: COMMENT:
//    why cast to the lentgh field?  Was the intent to display
//    charCol1 instead?
         ptr = (char*)&dataStruct3[0].length1;
         for (i=0; i < 8; i++)
         {
            printf("%x", ptr[i]);
         }
         printf("\n");
// sg: COMMENT:
//    length1 is a long int, should use %ld instead of %d or %lld.
//     is type different depending on architecture?
         printf("%-32s\n\n", dataStruct3[0].length1 == SQL_NULL_DATA ? (UCHAR*)"NULL" : dataStruct3[0].charCol1);
      }
// sg: COMMENT:
//    length1 is a long int, should use %ld instead of %d or %lld.
//     is type different depending on architecture?
      printf("indicator(d): %d\n", dataStruct[0].length1);
      printf("indicator(lld): %lld\n", dataStruct[0].length1);
// sg: COMMENT:
//    Hex is not displayed, print should be corrected.
      printf("indicator(hex): ");

      /* assign to char so we can dump out each byte */
// sg: COMMENT:
//    why cast to the lentgh field?  Was the intent to display
//    charCol1 instead?
      ptr = (char*)&dataStruct[0].length1;
      for (i=0; i < 8; i++)
      {
         printf("%x", ptr[i]);
      }
      printf("\n");
      printf("%-32s\n\n", dataStruct[0].length1 == SQL_NULL_DATA ? (UCHAR*)"NULL" : dataStruct[0].charCol1);

      dataStruct[0].length1 = -1;
      dataStruct2[0].length1 = -1;
      dataStruct3[0].length1 = -1;

      count++;
   }

// sg COMMENT:
//    Should SQLCloseCursor(hstmt) be called after the fetch?
// 

// SG: BUG:
//   "rc" was not set during the while loop, so this would be
//    the value from the last SQLBindCol call.
   if (rc == SQL_NO_DATA_FOUND) {
      printf ("SQLFetch returns: SQL_NO_DATA_FOUND\n");
      goto end;
   }
   if ((rc != SQL_SUCCESS) && (rc != SQL_SUCCESS_WITH_INFO)) {
      printf ("SQLFetch has Failed. RC=%d\n", rc);
      ODBC_error (henv, hdbc, hstmt);
      goto end;
   }

   /*
   ** Free Bind Buffers
   */
end:
   rc = SQLFreeStmt (hstmt, SQL_UNBIND);
   EnvClose(henv, hdbc);
}


