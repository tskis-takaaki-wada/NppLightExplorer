// utils_date.cpp

#include "stdafx.h"

//---------------------------------------------------------------------------------------------------------------------
//--- clase CCR3_DATE -------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------------------
CCR3_DATE::CCR3_DATE() {
   Clear();
}

CCR3_DATE::CCR3_DATE(time_t timeExpr) {
   Clear();
   CCR3_DATE::operator=(timeExpr);
}

CCR3_DATE::CCR3_DATE(LPCTSTR date) {
   if (!UTL_strlen(date)) {
      Clear();
   }
   else {
      _CRCHECK(UTL_strlen(date) == 17);
      UTL_strcpy(m_info, _T("00000000000000000"));
      UTL_strncpy(m_info, date, UTL_strlen(date));
      CUTL_BUFFER buf(5);
      UTL_strncpy(buf, m_info,    4); buf[4] = _T('\0'); m_yy = UTL_atoi(buf);
      UTL_strncpy(buf, m_info+4,  2); buf[2] = _T('\0'); m_mm = UTL_atoi(buf);
      UTL_strncpy(buf, m_info+6,  2); buf[2] = _T('\0'); m_dd = UTL_atoi(buf);
      UTL_strncpy(buf, m_info+8,  2); buf[2] = _T('\0'); m_hh = UTL_atoi(buf);
      UTL_strncpy(buf, m_info+10, 2); buf[2] = _T('\0'); m_mi = UTL_atoi(buf);
      UTL_strncpy(buf, m_info+12, 2); buf[2] = _T('\0'); m_ss = UTL_atoi(buf);
      UTL_strncpy(buf, m_info+14, 3); buf[3] = _T('\0'); m_fs = UTL_atoi(buf);
   }                                            
}

CCR3_DATE::CCR3_DATE(const CCR3_DATE &other) {
   UTL_strcpy(m_info, other.m_info);
   m_yy = other.m_yy;
   m_mm = other.m_mm;
   m_dd = other.m_dd;
   m_hh = other.m_hh;
   m_mi = other.m_mi;
   m_ss = other.m_ss;
   m_fs = other.m_fs;
}

CCR3_DATE::~CCR3_DATE() {}

CCR3_DATE &CCR3_DATE::operator=(const CCR3_DATE &date) {
   if (this != &date) {
      UTL_strcpy(m_info, date.m_info);
      m_yy = date.m_yy;
      m_mm = date.m_mm;
      m_dd = date.m_dd;
      m_hh = date.m_hh;
      m_mi = date.m_mi;
      m_ss = date.m_ss;
      m_fs = date.m_fs;
   }
   return *this;
}

CCR3_DATE &CCR3_DATE::operator=(LPCTSTR date) {
   if (!UTL_strlen(date)) {
      UTL_strcpy(m_info, _T("00000000000000000"));
      m_yy = m_mm = m_dd = m_hh = m_mi = m_ss = m_fs = 0;
   }
   else {
      _CRCHECK(UTL_strlen(date) == 17);
      UTL_strcpy(m_info, _T("00000000000000000"));
      UTL_strncpy(m_info, date, UTL_strlen(date));
      CUTL_BUFFER buf(5);
      UTL_strncpy(buf, m_info,    4); buf[4] = _T('\0'); m_yy = UTL_atoi(buf);
      UTL_strncpy(buf, m_info+4,  2); buf[2] = _T('\0'); m_mm = UTL_atoi(buf);
      UTL_strncpy(buf, m_info+6,  2); buf[2] = _T('\0'); m_dd = UTL_atoi(buf);
      UTL_strncpy(buf, m_info+8,  2); buf[2] = _T('\0'); m_hh = UTL_atoi(buf);
      UTL_strncpy(buf, m_info+10, 2); buf[2] = _T('\0'); m_mi = UTL_atoi(buf);
      UTL_strncpy(buf, m_info+12, 2); buf[2] = _T('\0'); m_ss = UTL_atoi(buf);
      UTL_strncpy(buf, m_info+14, 3); buf[3] = _T('\0'); m_fs = UTL_atoi(buf);
   }                                             
   return *this;
}

CCR3_DATE &CCR3_DATE::operator=(time_t timeExpr) {
    struct tm *tReg;
    CUTL_BUFFER target;
   
    tReg = localtime(&timeExpr);   
    target.Sf(_T("%04d%02d%02d%02d%02d%02d%02d000"),  // según la estructura TIMEREG 
        m_yy = (tReg->tm_year + 1900), 
        m_mm = tReg->tm_mon +1, 
        m_dd = tReg->tm_mday,
        m_hh = tReg->tm_hour,
        m_mi = tReg->tm_min,
        m_ss = tReg->tm_sec,
        m_fs = 0
    );
    UTL_strcpy(m_info, target);
    return *this;
}

void CCR3_DATE::SysDate() {
   CUTL_BUFFER target;
   SYSTEMTIME  st;

   ::ZeroMemory(&st, sizeof(SYSTEMTIME));
   ::GetLocalTime(&st);
    target.Sf(_T("%04d%02d%02d%02d%02d%02d%03d"),  /* según la estructura TIMEREG */
              m_yy = st.wYear, 
              m_mm = st.wMonth, 
              m_dd = st.wDay,
              m_hh = st.wHour,
              m_mi = st.wMinute,
              m_ss = st.wSecond,
              m_fs = st.wMilliseconds
    );
    UTL_strcpy(m_info, target);
}

BOOL CCR3_DATE::SetDate(int yy, int mm, int dd) {
   if ((yy || mm || dd) && !ChkDate(yy,mm,dd)) return FALSE;
   _stprintf(m_info, _T("%04d%02d%02d%s"), yy, mm, dd, m_info+8);
   m_yy = yy;
   m_mm = mm;
   m_dd = dd;
   return TRUE;
}

BOOL CCR3_DATE::SetTime(int hh, int mi, int ss, int fs) {
   if (!ChkTime(hh,mi,ss, fs)) return FALSE;
   _stprintf(m_info+8, _T("%02d%02d%02d%03d"), 
      m_hh = hh, 
      m_mi = mi, 
      m_ss = ss, 
      m_fs = fs
   );
   return TRUE;
}

void CCR3_DATE::ResetDate() {
   UTL_strncpy(m_info, _T("00000000"), 8);
   m_yy = m_mm = m_dd = 0;
}

void CCR3_DATE::ResetTime() {
   UTL_strncpy(m_info+8, _T("000000000"), 9);
   m_hh = m_mi = m_ss = m_fs = 0;
}

void CCR3_DATE::Clear() {      
   UTL_strcpy(m_info, _T("00000000000000000"));
   m_yy = m_mm = m_dd = m_hh = m_mi = m_ss = m_fs = 0;
}

BOOL CCR3_DATE::operator<(const CCR3_DATE &date) {
   return (UTL_strcmp(m_info, date.m_info) < 0) ? TRUE : FALSE;
}

BOOL CCR3_DATE::operator<=(const CCR3_DATE &date) {
   return (UTL_strcmp(m_info, date.m_info) <= 0) ? TRUE : FALSE;
}

BOOL CCR3_DATE::operator>(const CCR3_DATE &date) {
   return (UTL_strcmp(m_info, date.m_info) > 0) ? TRUE : FALSE;
}

BOOL CCR3_DATE::operator>=(const CCR3_DATE &date) {
   return (UTL_strcmp(m_info, date.m_info) >= 0) ? TRUE : FALSE;
}

BOOL CCR3_DATE::operator==(const CCR3_DATE &date) {
   return (UTL_strcmp(m_info, date.m_info) == 0) ? TRUE : FALSE;
}

UINT CCR3_DATE::SizeOf() { return 17; }

CCR3_DATE::operator time_t() {
   struct tm tReg;
   
   tReg.tm_year = m_yy - 1900;
   tReg.tm_mon  = m_mm -1;
   tReg.tm_mday = m_dd;
   tReg.tm_hour = m_hh; 
   tReg.tm_min  = m_mi; 
   tReg.tm_sec  = m_ss;
   return mktime(&tReg);
}

/*--- Formateo de fechas -------------------------------------------------------------------------------------------------*/

void CCR3_DATE::Format(formatStyle style, CUTL_BUFFER* target) {
   target->Realloc(50);
   
   switch (style) {
      case DDMMYY:
         target->Sf(_T("%c%c/%c%c/%c%c"), m_info[6],m_info[7],m_info[4],m_info[5],m_info[2],m_info[3]);
         break;
      case DDHHMI:
         target->Sf(_T("%c%c %c%c:%c%c"),m_info[6], m_info[7], m_info[8], m_info[9], m_info[10], m_info[11]);
         break;       
      case DDMMYYHHMISS:
         target->Sf(_T("%c%c/%c%c/%c%c %c%c:%c%c:%c%c"),          
            m_info[6],  m_info[7],
            m_info[4],  m_info[5],
            m_info[2],  m_info[3],
            m_info[8],  m_info[9],
            m_info[10], m_info[11],
            m_info[12], m_info[13]
         );
         break;               
      case DDMMYYHHMISSML:
         target->Sf(_T("%c%c/%c%c/%c%c %c%c:%c%c:%c%c,%c%c%c"),           
            m_info[6],  m_info[7],
            m_info[4],  m_info[5],
            m_info[2],  m_info[3],
            m_info[8],  m_info[9],
            m_info[10], m_info[11],
            m_info[12], m_info[13],
            m_info[14], m_info[15], m_info[16]
         );
         break;   
      case HHMISS:
         target->Sf(_T("%c%c:%c%c:%c%c"), m_info[8], m_info[9], m_info[10], m_info[11], m_info[12], m_info[13]);
         break;
      case HHMI:
         target->Sf(_T("%c%c:%c%c"),m_info[8], m_info[9], m_info[10], m_info[11]);
         break;       
      default:
         _CRCHECK(FALSE);
   }
}

BOOL CCR3_DATE::ChkDate(int yy, int mm, int dd) {
   if (!dd) return FALSE;
   switch (mm){
      case 1:
      case 3:
      case 5:
      case 7:
      case 8:
      case 10:
      case 12:
         if (dd > 31) return FALSE;
         break;
      case 4:
      case 6:
      case 9:
      case 11:
         if (dd > 30) return FALSE;
         break;
      case 2:
		   if ((((yy % 4) == 0) && ((yy % 100) != 0)) || ((yy % 400) == 0)) { // Si el año es bisiesto 
            if (dd > 29) return FALSE;
         }
         else if (dd > 28) return FALSE;
         break;
      default:
         return FALSE;
   }
   return TRUE;
}

BOOL CCR3_DATE::ChkTime(int hh, int mi, int ss, int fs) {
   return (hh >= 24 || mi >= 60 || ss >= 60 || fs >= 1000) ? FALSE : TRUE;
}

