// utils_parse.cpp

#include "stdafx.h"

/****************************************************************************************************************************/
/* CUTL_PARSE */

CUTL_PARSE::CUTL_PARSE() { 
   m_charSet = NULL;
   m_escape = NULL;
   SetStream(NULL); 
}

CUTL_PARSE::CUTL_PARSE(LPCTSTR srcStream, LPCTSTR charSet, TCHAR escape) { 
   SetCharSet(charSet, escape);
   SetStream(srcStream);
}

CUTL_PARSE::~CUTL_PARSE() {}

void CUTL_PARSE::SetCharSet(LPCTSTR charSet, TCHAR escape) {
   m_escape = escape;
   m_charSet.Sf(_T("%s%c"), UTL_Null(charSet), escape);
}

void CUTL_PARSE::SetStream(LPCTSTR srcStream) {
   m_stream = srcStream;
   m_offset = 0;   
   m_tokenType = T_NOTOKEN;
   m_tokenNumArgs = 0;
   m_tokenArgs = NULL;
}

CUTL_PARSE::token CUTL_PARSE::NextToken() {
   if (!m_stream.data) return T_ERROR;
   if (m_tokenType == T_EOF) return T_ERROR;
   m_tokenNumArgs = 0;
   m_tokenArgs = NULL;
   m_tokenType = T_NOTOKEN;
   UINT i;
   CUTL_BUFFER tmp;
   do {
      //FRAGMENTO DE STRING
      if ((i = (UINT)UTL_strcspn((LPTSTR)m_stream +m_offset, m_charSet)) > 0) {
         m_tokenType = T_STRING;
         _CRVERIFY(tmp.Realloc(i +1));
         tmp.NCopy((LPTSTR)m_stream +m_offset, i);
         m_tokenArgs += (LPCTSTR) tmp;
         m_offset += i;
      }
      //CONDICION DE CONTINUIDAD DE UN STRING
      if (m_stream[m_offset] && m_stream[m_offset] == m_escape && m_stream[m_offset+1] == m_escape) {
         m_tokenType = T_STRING;
         tmp.Sf(_T("%c"), m_escape);
         m_tokenArgs += tmp;
         m_offset += 2; 
         continue;
      }
      if (m_tokenType == T_STRING) {
         m_tokenNumArgs = 1;
         return T_STRING;
      }   
      // FIN DE CADENA
      if (!m_stream[m_offset]) return m_tokenType = T_EOF;
      // SECUENCIA DE ESCAPE
      if (m_stream[m_offset] == m_escape) {
         //Busca el final del comando
         if (!m_stream.Find(';', i, m_offset+1)) {
            m_tokenArgs = 0;
            m_tokenNumArgs = 1;
            return T_ERROR;
         }
         _CRVERIFY(tmp.Realloc(i - m_offset));
         tmp.NCopy((LPTSTR)m_stream +m_offset+1, i - m_offset-1);
         m_tokenArgs += (LPCTSTR) tmp;
         m_offset = i+1;
         //Cuenta y marca los parámetros
         m_tokenNumArgs = 1 + m_tokenArgs.RepCar(',', _T('\0'));
         return m_tokenType = T_ESCAPE;
      }
      //CHARSET
      m_tokenNumArgs = 1;
      m_tokenArgs.Realloc(2); m_tokenArgs[0] = m_stream[m_offset++];
      return m_tokenType = T_CHARSET;
   } while (TRUE);
   return (T_ERROR); //Para evitar warnings
}

CUTL_PARSE::token CUTL_PARSE::LookAhead() {
   if (!m_stream.data) return T_ERROR;
   if (m_tokenType == T_EOF) return T_ERROR;
   //Fragmentos de String
   if (UTL_strcspn((LPTSTR)m_stream +m_offset, m_charSet) > 0) return T_STRING;
   if (m_stream[m_offset] && m_stream[m_offset] == m_escape && m_stream[m_offset+1] == m_escape) return T_STRING;
   //Fin de Cadena
   if (!m_stream[m_offset]) return T_EOF;
   //Secuencia de Escape
   if (m_stream[m_offset] == m_escape) return T_ESCAPE;
   //Charset
   return T_CHARSET;
}

void CUTL_PARSE::Restart() {
   m_offset = 0;   
   m_tokenType = T_NOTOKEN;
   m_tokenNumArgs = 0;
   m_tokenArgs = NULL;
}

LPTSTR CUTL_PARSE::StrArg(UINT pos) {
   if (!pos || pos > m_tokenNumArgs) return NULL;
   int i = 0;
   while (--pos) i += UTL_strlen((LPTSTR) m_tokenArgs + i) +1; 
   return (LPTSTR)m_tokenArgs +i;
}                                                                                       

DWORD CUTL_PARSE::LongHexArg(UINT pos) {
   if (!pos || pos > m_tokenNumArgs) return 0L;
   int i = 0;
   while (--pos) i += UTL_strlen((LPTSTR) m_tokenArgs + i) +1; 
   return UTL_strtoul((LPTSTR)m_tokenArgs +i, NULL, 16);
}

long CUTL_PARSE::LongArg(UINT pos) {
   if (!pos || pos > m_tokenNumArgs) return 0;
   int i = 0;
   while (--pos) i += UTL_strlen((LPTSTR) m_tokenArgs + i) +1; 
   return UTL_atol((LPTSTR)m_tokenArgs +i);
}

int CUTL_PARSE::IntArg(UINT pos) {
   if (!pos || pos > m_tokenNumArgs) return 0;
   int i = 0;
   while (--pos) i += UTL_strlen((LPTSTR) m_tokenArgs + i) +1; 
   return UTL_atoi((LPTSTR)m_tokenArgs +i);
}

TCHAR CUTL_PARSE::ChrArg(UINT pos) {
   if (!pos || pos > m_tokenNumArgs) return _T('\0');
   int i = 0;
   while (--pos) i += UTL_strlen((LPTSTR) m_tokenArgs + i) +1; 
   return m_tokenArgs[i];
}

CUTL_PARSE::token CUTL_PARSE::xSetError() {
   m_tokenNumArgs = 0;
   m_tokenArgs = NULL;
   m_stream = NULL;
   m_offset = 0;   
   return m_tokenType = T_ERROR;
}

