// utils_buffer.cpp

#include "stdafx.h"

//---------------------------------------------------------------------------------------------------------------------
//--- clase CUTL_BUFFER --------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------------------
CUTL_BUFFER::CUTL_BUFFER() { data= NULL; length=0; }

CUTL_BUFFER::CUTL_BUFFER(LPCTSTR str) {
   data= NULL; length=0;
   Copy(str);
}

CUTL_BUFFER::CUTL_BUFFER(UINT size) {
   if (size > 0) length = _CRVERIFY(data = (LPTSTR) UTL_alloc(size, sizeof(TCHAR))) ? size : 0;
   else {
      data = NULL;
      length = 0;
   }
}

CUTL_BUFFER::CUTL_BUFFER(const CUTL_BUFFER &other) {
   data = NULL;
   length =0;
   _CRVERIFY(Realloc(other.length));
   if (data) UTL_strcpy(data, other.data);
}

CUTL_BUFFER::~CUTL_BUFFER() {
   if (data) UTL_free(data);
}

BOOL CUTL_BUFFER::Realloc(UINT size) {
   if (data) UTL_free(data);
   data = NULL;
   length = 0;
   if (!size) return TRUE;
   if (!(data = (LPTSTR) UTL_alloc(size, sizeof(TCHAR)))) return false;    
   length = size;
   return TRUE;
}

BOOL CUTL_BUFFER::Accept(CUTL_BUFFER &other) {
   if (data) UTL_free(data);
   //asigno el contenido del otro
   data = other.data;
   length = other.length;
   //desvinculo al otro
   other.data = NULL;
   other.length = 0;  
   return TRUE;
}

LPTSTR CUTL_BUFFER::Detach() {
   LPTSTR temp = data;
   data = NULL;
   length = 0;
   return temp;
}

LPTSTR CUTL_BUFFER::NCopy(LPCTSTR string2, size_t count) {
   _CRCHECK(!data || data != string2);
   if ((UINT) length <= count) _CRVERIFY(Realloc((UINT)count +1));
   UTL_strncpy(data, UTL_Null(string2), count);
   data[count] = _T('\0');
   return data;
}

LPTSTR CUTL_BUFFER::Copy(LPCTSTR string2) {
   if (data == string2) return data;
   if (!string2) _CRVERIFY(Realloc(0));
   else {
      _CRVERIFY(Realloc(UTL_strlen(string2) +1));
      UTL_strcpy(data, string2);
   }
   return data;
}

LPTSTR CUTL_BUFFER::Cat(LPCTSTR string2) {
   _CRCHECK(!data || data != string2);
   if (!data) {
      _CRVERIFY(Realloc(UTL_strlen(string2) +1));
      UTL_strcpy(data, UTL_Null(string2));
   }   
   else if (Len() + UTL_strlen(string2) + 1 > length) {
      LPTSTR p = (LPTSTR) UTL_alloc(length = (Len() + UTL_strlen(string2) + 1), sizeof(TCHAR));
      if (!p) return data;    
      UTL_strcpy(p, data);
      UTL_strcat(p, UTL_Null(string2));
      UTL_free(data);
      data = p;
   }
   else {
      UTL_strcat(data, UTL_Null(string2));
   }   
   return data;
}

LPTSTR CUTL_BUFFER::InsStr(LPCTSTR str, UINT numChars, UINT pos, BOOL forceUseNumChars) {
   _CRVERIFY(pos <= Len());
   
   if (!forceUseNumChars) numChars = min(numChars, (UINT)UTL_strlen(str));
   if (!numChars) return data;
   if (!data) _CRVERIFY(Realloc(numChars+1));
   UINT newLen = Len() + numChars +1; 
   if (length < newLen) {
      // se expande el buffer + 10 para permitir algunas llamadas reiteradas sin cambiar de buffer
      LPTSTR p = (LPTSTR) UTL_alloc(length = newLen, sizeof(TCHAR));
      if (!p) return data;    
      UTL_strcpy(p, data);
      UTL_free(data);
      data = p;
   } 
   UTL_memmove(data + pos+numChars, data + pos, Len()-pos+1);
   UTL_strncpy(data + pos, UTL_Null(str), numChars);
   return data;
}

LPTSTR CUTL_BUFFER::InsCar(TCHAR ch, UINT pos) {
   _CRVERIFY(pos <= Len());
   if (!data) _CRVERIFY(Realloc(2));
   if (length == Len() + 1) {
      // se expande el buffer + 10 para permitir algunas llamadas reiteradas sin cambiar de buffer
      LPTSTR p = (LPTSTR) UTL_alloc(length += 10, sizeof(TCHAR));
      if (!p) return data;    
      UTL_strcpy(p, data);
      UTL_free(data);
      data = p;
   }
   //UTL_memmove(data + pos + 1, data + pos, Len() - pos + 1);
   UTL_memmove(data + pos + 1, data + pos, UTL_strlen(data) - pos + 1);
   data[pos] = ch;
   return data;
}

UINT CUTL_BUFFER::RepCar(TCHAR replaceCh, TCHAR withCh, UINT start) {
   //_CRCHECK(start < Len());
   if (!data) return 0;
   
   LPTSTR p = data + start;
   UINT count = 0;
   while (p = UTL_strchr(p, replaceCh)) {
      *(p++) = withCh;
      count++;
   }
   return count;
}

void CUTL_BUFFER::RemoveCar(UINT pos) {
   UINT len = Len();

   if (!_CRVERIFY(pos < len )) return;
   if (!_CRVERIFY(data)) return;
   UTL_memmove(data + pos, data + pos+1, len-pos);
}

CUTL_BUFFER &CUTL_BUFFER::Sf(LPCTSTR fmt, ... ) {
   _CRCHECK(!data || data != fmt);
   va_list marker;
   BOOL enough = FALSE;
   static UINT step = 512;
   int total;
   
   va_start(marker, fmt );
   if (!data) Realloc(step);
   do {
      if ((total = UTL_vsnprintf(data, length-1, fmt, marker)) == -1) Realloc(length + step);
      else {
         data[total] = _T('\0');
         enough = TRUE;
      }
   } while (!enough);
   va_end( marker );
   return *this;
}

CUTL_BUFFER &CUTL_BUFFER::SfVa(LPCTSTR fmt, va_list args) {
   _CRCHECK(!data || data != fmt);
   BOOL enough = FALSE;
   static UINT step = 512;
   
   if (!data) Realloc(step);
   do {
      if (UTL_vsnprintf(data, length, fmt, args) == -1) Realloc(length + step);
      else enough = TRUE;
   } while (!enough);
   return *this;
}

long   CUTL_BUFFER::AToL() { return _ttol(UTL_Null(data)); }
double CUTL_BUFFER::AToF() { return _tstof(UTL_Null(data)); }
int    CUTL_BUFFER::AToI() { return _ttoi(UTL_Null(data)); }

LPCTSTR CUTL_BUFFER::IToA(int value, int radix) {
   if (length <= 40) Realloc(40);
   return _itot(value, data,radix);
}

LPCTSTR CUTL_BUFFER::LToA(long value, int radix) {
   if (length <= 40) Realloc(40);
   return _ltot(value, data,radix);
}

LPCTSTR CUTL_BUFFER::ULToA(unsigned long value, int radix) {
   if (length <= 40) Realloc(40);
   return _ultot(value, data,radix);
}

CUTL_BUFFER &CUTL_BUFFER::Trim() {
   if (data && Len()) {
      // Elimina los espacios a la derecha
      UINT i = Len() -1;
      for (;data[i] == ' '; i--);
      data[i+1] = _T('\0');
      // Elimina los espacios a la izquierda
      for (i = 0; data[i] == ' '; i++);
      UTL_memmove(data, data + i, Len() - i +1);
   }
   return *this;   
}

BOOL CUTL_BUFFER::Find(LPCTSTR string, UINT &found, UINT start) const {
   if (!data || start >= Len()) return FALSE;
   _CRCHECK(string);
   LPCTSTR p = UTL_strstr(data + start, string);
   if (p) {
      found = (UINT) (p - data);
      return TRUE;
   }
   else return FALSE;
}

BOOL CUTL_BUFFER::Find(const TCHAR ch, UINT &found, UINT start) const {
   if (!data || start >= Len()) return FALSE;
   LPCTSTR p = UTL_strchr(data + start, ch);
   if (p) {
      found = (UINT) (p - data);
      return TRUE;
   }
   else return FALSE;
}

BOOL CUTL_BUFFER::ReverseFind(const TCHAR ch, UINT &found) const {
   if (!data) return FALSE;
   LPCTSTR p = UTL_strrchr(data, ch);
   if (p) {
      found = (UINT) (p - data);
      return TRUE;
   }
   else return FALSE;
}

BOOL CUTL_BUFFER::FindOneOf(LPCTSTR set, UINT &found) const {
   if (!data) return FALSE;
   found = (UINT)UTL_strcspn(data, UTL_Null(set));
   return found < (UINT)UTL_strlen(data) ? TRUE : FALSE;
}


/*--- métodos contra ventanas ----------------------------------------------------------------------------------------------*/
TCHAR &CUTL_BUFFER::operator[](UINT index) const {
   static TCHAR x = _T('\0');
   
   if (index >= length) return x;
   return data[index];
}

TCHAR &CUTL_BUFFER::operator[](int index) const {
   static TCHAR x = _T('\0');

   if (index < 0 || UINT(index) >= length) return x;
   return data[index];
}

CUTL_BUFFER &CUTL_BUFFER::operator=(const CUTL_BUFFER &buf) {
   if (this != &buf) {
      _CRVERIFY(Realloc(buf.length));
      UTL_strncpy(data, buf.data, length);   
   }
   return *this;
}

CUTL_BUFFER &CUTL_BUFFER::operator=(LPCTSTR str) {
   if (str == data) return *this; 
   if (!str) 
      _CRVERIFY(Realloc(0));
   else {
      _CRVERIFY(Realloc(UTL_strlen(str) +1));
      UTL_strcpy(data, str);
   }
   return *this;
}

CUTL_BUFFER &CUTL_BUFFER::operator+=(LPCTSTR str) {
   _CRCHECK(!data || data != str);
   if (str) Cat(str);
   return *this;
}

