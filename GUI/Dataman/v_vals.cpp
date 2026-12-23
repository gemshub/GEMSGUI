//-------------------------------------------------------------------
// $Id: v_vals.cpp 968 2007-12-13 13:23:32Z gems $
//
// Implementation of TValBase, TVal and its templates
//
// Copyright (C) 1996-2021 A.Rysin, S.Dmytriyeva
//
// This file is part of the GEM-Selektor GUI library which uses the
// Qt v.4 cross-platform App & UI framework (https://qt.io/download-open-source)
// under LGPL v.2.1 (http://www.gnu.org/licenses/lgpl-2.1.html)
//
// This file may be distributed under the GPL v.3 license

//
// See http://gems.web.psi.ch/ for more information
// E-mail gems2.support@psi.ch
//-------------------------------------------------------------------


#include <algorithm>
#include <cstring>
#include <memory>
#include "v_vals_impl.h"
#include "GEMS3K/v_detail.h"

int TValBase::doublePrecision = 7;

const char* S_EMPTY	=    "`";
const char* S_ANY  	=    "*";


TValBase::~TValBase()
{}

/* defining values EMPTY and ANY for different types
    Note: for some reason static constants in template classes
    did not go well for Borland C++, we must use functions members
*/

template<> short TVal<short>::EMPTY()
{
    return  SHORT_EMPTY;
}
template<> short TVal<short>::ANY()
{
    return  SHORT_ANY;
}

template<> unsigned short TVal<unsigned short>::EMPTY()
{
    return USHORT_EMPTY;
}
template<> unsigned short TVal<unsigned short>::ANY()
{
    return USHORT_ANY;
}

template<> long TVal<long>::EMPTY()
{
    return LONG_EMPTY;
}
template<> long TVal<long>::ANY()
{
    return LONG_ANY;
}

template<> unsigned long TVal<unsigned long>::EMPTY()
{
    return ULONG_EMPTY;
}
template<> unsigned long TVal<unsigned long>::ANY()
{
    return ULONG_ANY;
}

template<> float TVal<float>::EMPTY()
{
    return FLOAT_EMPTY;
}
template<> float TVal<float>::ANY()
{
    return FLOAT_ANY;
}

template<> double TVal<double>::EMPTY()
{
    return DOUBLE_EMPTY;
}
template<> double TVal<double>::ANY()
{
    return DOUBLE_ANY;
}

template<> unsigned char TVal<unsigned char>::EMPTY()
{
    return UCHAR_EMPTY;
}
template<> unsigned char TVal<unsigned char>::ANY()
{
    return UCHAR_ANY;
}

template<> signed char TVal<signed char>::EMPTY()
{
    return SCHAR_EMPTY;
}
template<> signed char TVal<signed char>::ANY()
{
    return SCHAR_ANY;
}

template<> char TVal<char>::EMPTY()
{
    return CHAR_EMPTY;
}
template<> char TVal<char>::ANY()
{
    return CHAR_ANY;
}

template<>
bool TVal<double>::IsAny(int ndx) const
{
    if( static_cast<double*>(ptr)[ndx] >= ANY() )
        return true;
    return false;
}

template<>
bool TVal<double>::IsEmpty(int ndx) const
{
    double value = static_cast<double*>(ptr)[ndx];
    if(  value > 0 && value <= EMPTY() )
        return true;
    return false;
}

template<>
bool TVal<float>::IsAny(int ndx) const
{
    if( static_cast<float*>(ptr)[ndx] >= ANY() )
        return true;
    return false;
}

template<>
bool TVal<float>::IsEmpty(int ndx) const
{
    float value = static_cast<float*>(ptr)[ndx];
    if( value > 0 && value <= EMPTY() )
        return true;
    return false;
}

// explicit instantiation of the templates
//template struct TVal<short>;
//template struct TVal<long>;
//template struct TVal<float>;

size_t utf8CharLength( const char* text, size_t size )
{
    if( size == 0 )
        return 0;
    auto byte = [text]( size_t i ) { return static_cast<unsigned char>(text[i]); };
    const unsigned char first = byte(0);
    if( first < 0x80 )
        return 1;

    size_t length = 0;
    if( first >= 0xC2 && first <= 0xDF )
        length = 2;
    else if( first >= 0xE0 && first <= 0xEF )
        length = 3;
    else if( first >= 0xF0 && first <= 0xF4 )
        length = 4;
    if( length == 0 || length > size )
        return 0;
    for( size_t i=1; i<length; i++ )
        if( (byte(i) & 0xC0) != 0x80 )
            return 0;
    // forms that are too long, surrogates, and values above U+10FFFF
    if( ( first == 0xE0 && byte(1) < 0xA0 ) || ( first == 0xED && byte(1) > 0x9F ) ||
        ( first == 0xF0 && byte(1) < 0x90 ) || ( first == 0xF4 && byte(1) > 0x8F ) )
        return 0;
    return length;
}

// Copies a text into a field of len bytes and fills the rest with zeros.
// A UTF-8 character that does not fit completely is left out.
static void copyText( char* field, const char* text, size_t len )
{
    const size_t size = strlen( text );
    size_t end = std::min( size, len );
    if( size > len )
        for( size_t back=1; back<4 && back<=len; back++ )
            if( utf8CharLength( text+len-back, size-(len-back) ) > back )
            {
                end = len-back;
                break;
            }
    memmove( field, text, end );
    memset( field+end, 0, len-end );
}

// specific functions definitions
bool TValFixString::SetString(const char* s, int ndx)
{
    //  if( strlen(s) >= len )
    //  { // cutting extra symbols
    copyText( static_cast<char*>(ptr)+ndx*len, s, len );
    // ptr[ndx*len + len-1] = '\0';
    //  }
    //  else
    //    strcpy(&ptr[ndx*len], s);

    return true;
}

bool TValString::SetString(const char* s, int )
{
    int l = static_cast<int>( strlen(s) );
    if( l > size && dynamic )
        Alloc(l);

    copyText( static_cast<char*>(ptr), s, size );
    if(dynamic)
    static_cast<char*>(ptr)[size] = '\0';
//    else
//    ((char*)ptr)[size-1] = '\0';

    return true;
}

// transfered from v_vals.h

#ifndef _WIN32

template<> bool TVal<signed char>::SetString(const char* s, int ndx)
{
    std::string ss = s;
    strip( ss );
    if( /*ss.empty() ||*/ ss==S_EMPTY )
    {
        static_cast<signed char*>(ptr)[ndx] = EMPTY();
        return true;
    }

    if( ss == S_ANY )
    {
        static_cast<signed char*>(ptr)[ndx] = ANY();
        return true;
    }

    auto sv = std::make_shared<char>( ss.length()+3 );
    signed short v;
    if( sscanf(ss.c_str(), "%hd%s", &v, sv.get() ) != 1 )
        return false;
    if( v<-127 || v>127 )
        return false;

    static_cast<signed char*>(ptr)[ndx] = static_cast<signed char>(v);
    return true;
}

#endif

//--------------------- End of v_vals.cpp ---------------------------


