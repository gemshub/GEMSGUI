//-------------------------------------------------------------------
// $Id: m_sdata.h 968 2007-12-13 13:23:32Z gems $
//
// Declaration of TSData class, config and calculation functions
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

#ifndef _r_sdata_h_
#define _r_sdata_h_

#include "v_module.h"

const int
MAXSDNAME = 20,
            MAXSDYEAR = 5,
                        MAXSDTYPE = 7,
                                    MAXSDSTRING = 72,
                                                  V_SDKWD_LEN = 32;
struct elmWindowData;
struct cmSetupData;

// Module TSData
// Screenform & chain SDATA_
class TSData : public TCModule
{
    char auth[MAXSDNAME+1];  //Author's name(s)
    char year[MAXSDYEAR+1];  //Year
    char type[MAXSDTYPE+1];  //Ref Type: pap book diss rep map dset code
    char Nkwd;             // number of key words
    bool Pref;             // exist abstract
    char authors[MAXSDSTRING]; //Author(s), complete
    char editn[MAXSDSTRING];   //Edition (journal), editors, city,...
    char volyr[MAXSDSTRING];   //Year, volume, issue
    char pages[MAXSDSTRING];   //Pages, other data
    char *refs;    //Next record key of Data Source
    char notes[MAXSDSTRING];   //Comments
    char *title;
    char *abstr;               //Abstract
    char *kwd[V_SDKWD_LEN];    //List of keywords [0:Nkwd] (reserved)

    char chs[5];
    short nREf;

protected:

public:

    static TSData* pm;

    TSData( uint nrt );
    const char* GetName() const override
    {
        return "SDref";
    }

    void ods_link( int i=0) override;
    void dyn_set( int i=0) override;
    void dyn_kill( int i=0) override;
    void dyn_new( int i=0) override;
    void set_def( int i=0) override;

    int RecBuild( const std::string& key, int mode = VF_UNDEF ) override;
    void RecSave( const std::string& key, bool onOld ) override; // Added 09.04.03 KD
    bool ImplementedPrint() const override
    { return true; }
    void RecordPrint( const char *key=0 ) override; //sddata key
    void CopyRecords( const std::string& prfName, std::set<std::string>& SDlist );
    void TryRecInp( const std::string& key_, time_t& time_s, int q, bool save = true ) override;


    //void CmHelp();
    const char* GetHtml() override;                       // 05.01.01
    char *getAbstr() const
     { return abstr;  }             //Abstract

};


#endif // _m_sdata_h

