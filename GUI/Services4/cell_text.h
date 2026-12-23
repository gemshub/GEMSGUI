//-------------------------------------------------------------------
// Text of a data object cell: decoding for the display, check before it is written
//
// This file is part of the GEM-Selektor GUI library which uses the
// Qt cross-platform App & UI framework (https://qt.io/download-open-source)
// under LGPL v.2.1 (http://www.gnu.org/licenses/lgpl-2.1.html)
//
// This file may be distributed under the GPL v.3 license
//-------------------------------------------------------------------

#ifndef CELL_TEXT_H
#define CELL_TEXT_H

#include <cmath>
#include <limits>
#include <stdexcept>
#include <string>
#include <QLocale>
#include <QRegularExpression>
#include <QString>
#include "v_object.h"

/// The text of a data object for the display. Texts are stored as UTF-8; older records also have Latin-1.
/// Each byte that is not part of a valid UTF-8 character is read as Latin-1.
inline QString textFromObject( const std::string& bytes )
{
    QString text;
    size_t begin = 0, pos = 0;
    while( pos < bytes.size() )
    {
        const size_t length = utf8CharLength( bytes.data()+pos, bytes.size()-pos );
        if( length > 0 )
        {
            pos += length;
            continue;
        }
        text += QString::fromUtf8( bytes.data()+begin, static_cast<qsizetype>(pos-begin) );
        text += QChar( static_cast<unsigned char>(bytes[pos]) );
        begin = ++pos;
    }
    text += QString::fromUtf8( bytes.data()+begin, static_cast<qsizetype>(pos-begin) );
    return text;
}

/// The decimal sign of the PC's settings: a comma or a point.
inline QChar decimalSign()
{
    static const QChar sign = QLocale::system().decimalPoint() == "," ? ',' : '.';
    return sign;
}

/// A number text of the program (decimal point) as the user sees it.
inline QString shownNumber( QString number )
{
    return number.replace( '.', decimalSign() );
}

/// A number text of the user as the program reads it (decimal point). A text with both signs is not changed.
inline QString programNumber( QString number )
{
    if( decimalSign() == ',' && !number.contains('.') )
        number.replace( ',', '.' );
    return number;
}

/// Removes the spaces and invisible characters around a number and replaces typographic minus signs by '-'.
inline QString cleanNumberText( QString text )
{
    text.remove( QChar(0x200B) );   // zero width space
    text.remove( QChar(0xFEFF) );   // byte order mark
    text.replace( QChar(0x2212), '-' );   // minus sign
    text.replace( QChar(0x2013), '-' );   // en dash
    return text.trimmed();   // also no-break and thin spaces
}

/// Checks that a text of the user can be stored in a cell of this type.
/// For a number, the text is cleaned and gets a decimal point, as the program needs it.
/// An empty text and the signs for "no data" (---, `) and "any" (*) are always accepted.
/// \return an empty string if the text is good, or the reason why it is refused
inline QString checkCellText( int type, QString& text )
{
    if( type == A_ || type == B_ )
    {
        if( !text.isEmpty() && text[0].unicode() > 127 )
            return QString("'%1' is not a letter, digit or sign that this field can store.").arg( text.left(20) );
        return QString();
    }

    const bool isReal = ( type == D_ || type == F_ );
    const bool isInteger = ( type == I_ || type == U_ || type == L_ || type == X_ || type == H_ );
    if( !isReal && !isInteger )
        return QString();

    QString number = cleanNumberText( text );
    if( number.isEmpty() || number == "---" || number == S_EMPTY || number == S_ANY )
    {
        text = number;
        return QString();
    }

    const QString shown = text.simplified().left(40);
    const QString outside = QString("'%1' is outside the range of this field.").arg( shown );

    if( isReal )
    {
        if( decimalSign() == ',' )
        {
            static const QRegularExpression thousands( "\\A[+-]?[1-9][0-9]{0,2}(\\.[0-9]{3})+\\z" );
            if( thousands.match( number ).hasMatch() )
                return QString("'%1' is not clear: the point can be a decimal sign or a thousands separator. "
                               "Use ',' as the decimal sign, and no thousands separator.").arg( shown );
        }
        number = programNumber( number );
        const QString word = number.toLower();
        if( word == "inf" || word == "-inf" || word == "nan" )
        {
            text = word;
            return QString();
        }
        static const QRegularExpression real( "\\A[+-]?([0-9]+\\.?[0-9]*|\\.[0-9]+)([eE][+-]?[0-9]+)?\\z" );
        if( !real.match( number ).hasMatch() )
        {
            QString reason = QString("'%1' is not a number.").arg( shown );
            if( number.contains(',') || number.count('.') > 1 )
                reason += QString(" Use '%1' as the decimal sign, and no thousands separator.").arg( decimalSign() );
            return reason;
        }
        try
        {
            const double value = std::stod( number.toStdString() );
            if( type == F_ && std::fabs(value) > static_cast<double>(std::numeric_limits<float>::max()) )
                return outside;
        }
        catch( const std::out_of_range& )
        {
            return outside;
        }
    }
    else
    {
        static const QRegularExpression integer( "\\A[+-]?[0-9]+\\z" );
        if( !integer.match( number ).hasMatch() )
            return QString("'%1' is not an integer number.").arg( shown );

        bool ok = false;
        if( type == X_ )
        {
            const qulonglong value = number.toULongLong( &ok );
            ok = ok && value <= std::numeric_limits<unsigned long>::max();
        }
        else
        {
            const qlonglong value = number.toLongLong( &ok );
            qlonglong low = std::numeric_limits<long>::min(), high = std::numeric_limits<long>::max();
            if( type == I_ )
            {   low = std::numeric_limits<short>::min(); high = std::numeric_limits<short>::max(); }
            else if( type == U_ )
            {   low = 0; high = std::numeric_limits<unsigned short>::max(); }
            else if( type == H_ )
            {   low = -127; high = 127; }
            ok = ok && value >= low && value <= high;
        }
        if( !ok )
            return outside;
    }
    text = number;
    return QString();
}

#endif // CELL_TEXT_H
