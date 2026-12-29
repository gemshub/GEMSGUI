//-------------------------------------------------------------------
// $Id: m_icomp.h 968 2007-12-13 13:23:32Z gems $
//
// Declaration of TIComp class, config and calculation functions
//
// Rewritten from C to C++ by S.Dmytriyeva
// Copyright (C) 1995-2001 S.Dmytriyeva, D.Kulik
//
// This file is part of a GEM-Selektor library for thermodynamic
// modelling by Gibbs energy minimization
// Uses: GEM-Selektor GUI GUI DBMS library, gems/lib/gemvizor.lib
//
// This file may be distributed under the GPL v.3 license

//
// See http://gems.web.psi.ch/ for more information
// E-mail: gems2.support@psi.ch
//-------------------------------------------------------------------
//

#ifndef _m_icomp_h_
#define _m_icomp_h_

#include "v_module.h"

class QJsonArray;

typedef struct
{ // Description  ICOMP
  char //symb[MAXICNAME], // "Symbol of Independent Component (IC)"
    //type[MAXSYMB],   // "IC class { e a z v <isotope> }"
    //grp[MAXICGROUP], // "Record Key Comment to IC description"
    sst[MAXSYMB],    // "Code of standard aggregate state { s l g a }"
    name[MAXFORMULA],// "Name of Independent Component"
    form[MAXFORMULA],// "Formula of Independent Component"
    dc_ref[DC_RKLEN];// "Reference to DCOMP record (reserved)"
  
  float awt,   // "Atomic (molar) mass, g/atom (g/mole)"
    aSs,   // "Atomic entropy S0 at standard state, J/mole/K"
    aCp,   // "Atomic heat capacity Cp0 at standard state, J/mole/K"
    aVs,   // "Atomic volume V0 at standard state, cm3/mole"
    arad,  // "Ionic radius,  (reserved)"
    idis;  // "Relative isotope abundance { 1; number }"
  
  short val,   // "Default valence number (charge) in compounds"
    num,     // "Index in Periodical (Mendeleev's) table"
    coor;    // "Default coordination number (reserved)"
  char *tprn;  // Print bufer
}

ICOMP;

struct elmWindowData;
struct icSetupData;


// Current IComp
class TIComp : public TCModule
{
    ICOMP ic[1];

protected:


public:

    static TIComp* pm;

    ICOMP *icp;

    TIComp( uint nrt );

    const char* GetName() const override
    {
        return "IComp";
    }

    void ods_link( int i=0) override;
    void dyn_set( int i=0) override;
    void dyn_kill( int i=0) override;
    void dyn_new( int i=0) override;
    void set_def( int i=0) override;

    void RecInput( const std::string& key ) override;
    int RecBuild( const std::string& key, int mode = VF_UNDEF ) override;
    //void CmHelp();
    const char* GetHtml() override;
    //void RecBild( const char *key );
    //void RecCalc( const std::string& key );

    void GetElements( bool isotopes, TCStringArray& aIC, TCIntArray& aIndMT );
    void CopyElements( const std::string& prfName,
                       elmWindowData el_data, icSetupData st_data );

    QJsonArray all_to_thermofun();
};

#endif  // _m_icomp_h
