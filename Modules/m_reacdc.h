//-------------------------------------------------------------------
// $Id: m_reacdc.h 1048 2008-03-28 13:21:27Z wagner $
//
// Declaration of TReacDC class, config and calculation functions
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
#ifndef _m_reacdc_h_
#define _m_reacdc_h_

#include "m_dcomp.h"

const int RE_RKLEN = 32;

typedef struct
{ // Description  REACDC
  char pstate[MAXSYMB],// Aggregate state of reaction-defined DC at Tr,Pr
    psymb[MAXDRGROUP],   // Identifier of REACDC group
    dcn[MAXDCNAME],      // Name of reaction-defined DC
    atyp[MAXSYMB],       // Code of thermodynamic dataset
    pct[6], //Mode of calculation of thermodynamic properties{CHKSIX}
    //Mode of T-dependency { SHBKWALX123ZREGDC }
    //Mode of P-dependency { N0CKVBEGFAZ }
    // reserved
    PreC,   // DC class code { TESKWGVCHNIJM0123456789XYZABPQRO }
    PreU,      // Units of energy   { j;  JcCN reserved }
    PreV,      // Units of volume   { j;  cLa reserved }
    PreP,      // Units of pressure Pr   { b;  BpPA reserved }
    PreT,      // Units of temperature Tr   { C; KF reserved }
    PreR1,     // reserved

    PreKT,// Flag for lgK=f(T) coefficients { +*- }
    PreKP,// Flag for lgK(Tf,Pf) array for lgK interpolation {+*-}
    PreDS,// Flag for coefficients of electrostatic models {+*-}
    PreDV,     //Flag for dVr=f(P,T) coefficients {+*-}
    PreDC,     // Flag for dCpr=f(T) coefficients  {+*-}
    PrSVC,     //Will TP vary along SVC curve only? {+-} (reserved)
    PrAki,     // Flag for coefficients of HKF EOS {+-} (reserved)
    PrIso,     // Is reaction-defined DC an isotope form? {+-}

    rmtm[MAXRMTM],     // Date when this REACDC definition was created
    name[MAXFORMULA],  // Full name of reaction and reaction-defined DC
    form[MAXFORMULA],  // Chemical formula of reaction-defined DC
    *rDC;   // DC codes: n-new r-REACDC d-DCOMP f-fictive
  char (*DCk)[DC_RKLEN];// List of DC keys (names) involved in reaction [0:nDC-1]

  short nDC,     // N of DC in reaction, reaction-defined DC is the last one
    NcKt,     // N of nonzero coeffs of logK = f(T) equation
    NcKp,     // N of nonzero coeffs of dVr = f(P,T) equation
    NcSt,     //N of nonzero coeffs of electrostatic equations (reserved)
    NcCt,     // N of nonzero coeffs of dCpr = f(T) equation
    nTp,      // N of interpolation points along T
    nPp,      // N of interpolation points along P
    Nsd;      // N of references to Data Sources

  float Zz,      // Reaction-defined DC formula charge
    mwt;     // Molecular mass of reaction-defined DC, g/mole

  double Ks[3],  //K (stability constant) of reaction at Tr,Pr(isotopic:alpha)
    //log K of reaction at Tr,Pr (isotopic: 1000ln(alpha))
    // Uncertainty of logK
    Gs[3],   // dG of reaction at Tr, Pr  (J/mole)
    //Apparent standard free energy of reacdef-DC formation from IC g0 (J/mole)
    // Uncertainty of g0  dev(g0) (J/mole)
    Hs[3];   // dH of reaction at Tr, Pr (J/mole)
    //Apparent standard enthalpy of reacdef-DC formation from IC h0 (J/mole)
    // Uncertainty of h0  dev(h0) (J/mole)

  float  Ss[3],//dS of reaction at Tr, Pr (J/mole/K)
    //Absolute entropy of reacdef-DC at standard state S0 (J/mole/K)
    //Uncertainty of S0  dev(S0) (J/mole/K)
    Cps[3],// dCp of reaction at Tr, Pr (J/mole/K)
    //Heat capacity of reacdef-DC at standard state Cp0 (J/mole/K)
    //Uncertainty of Cp0  dev(Cp0) (J/mole/K)
    Vs[3], // dV of reaction at Tr, Pr (J/bar)
    //Molar volume of reacdef-DC at standard state Vm0 (J/bar)
    //Uncertainty of Vm0  dev(Vm0) (J/bar)
    Nix[3],//Mole fraction of counter-isotope in natural mixture (element)
    //  reserved; reserved
    Pst,     // Reference pressure Pr (bar)
    TCst,    // Reference temperature Tr (?
    Comp,    // Coefficient of isothermal compressibility of reacdef DC
    Expa,    // Coefficient of isobaric expandability of reacdef DC
    Der,// Ion-size par.a0,A(Debye-Hueckel aq species);�max,1/nm2(sorbates)
    DerB;    // Indiv.par. b (for III Debye-Hueckel aq species)

  double *scDC; // Stoichiometry coefficients of DC in reaction (reagents < 0)

  float *TCint, // Vector or interval of temperature T  [0:nTp-1 > 1]
    *Pint,  // Vector or interval of pressure P  [0:nPp-1 > 1]
    *DCp,   // Coefficients of dCpr = f(T) equation (reserved) [MAXCPCOEF]
    *HKFc,  // Coeffs a1-a4, c1,c2, w, rAB for HKF EOS of reaction (reserved)
    // [MAXHKFCOEF]
    *DVt,   // Coeffs for dVr = f(P,T) equation (reserved) [MAXVTCOEF]
*DSt,   // Coeffs for modified Ryzhenko-Bryzgalin electrostatic model [MAXCPCOEF]
    *pKt,//Coefficients of logK = f(T) or 1000ln(alpha) = f(T) equation:a0
    //  a1 *T    (isotopic: a1/T)
    //  a2 /T    (isotopic: a2/T^2)
    // a3 *lnT  (isotopic: a3/T^3)
    // a4 /T^2  (isotopic: a4/T^4)
    // a5 *T^2
    // a6 /T^0.5            [MAXCPCOEF]
    *logK // Array of logK(T,P) values for interpolation[0:nTp-1][0:nPp-1]
    ;
  char (*sdref)[V_SD_RKLEN]; // List of Data Source SDref keys
  char (*sdval)[V_SD_VALEN]; // Comments to Data Source references 0:Nsd-1
    // work arrays
  double (*ParDC)[6]; // Gs, Hs, Ss, Cps, Vs values for DC in reaction (columns)
  char *tprn;               // internal
}

REACDC;

struct elmWindowData;
struct rdSetupData;

// Current ReacDC
class TReacDC : public TCModule
{
    REACDC rc[8];

protected:

    void w_dyn_kill();
    void w_dyn_new();
    void Convert_Cp_to_KT( int CE );
    void Convert_KT_to_Cp( int CE );
    void Recalc( int q, const char *key  );
    void Recalc_rDCN( double foS );
    void Recalc_rDCD();
    void Recalc_ISO1( double foS );
    void Recalc_ISO2( double foS );
    void Calc_rDCD( int q, int p );
    void calc_tphkf_r( int q, int p );

    void calc_lgk_r( int q, int p, int CE, int CV );
    void calc_r_interp( int q, int p, int CE, int CV );
    void calc_iso_a( int q, int p );
    void calc_exion_r( int q, int p );
    void calc_tpcv_r( int q, int p, int CM, int CV );
    //  Calc volume if calc params of reaction
    void calc_tpcv_r2( int q, int p, int CM, int CV );

    // How P changes G of a reaction-defined DC (see volumeChain)
    enum class VolumeChain { Model, Own, Constant, None };
    VolumeChain volumeChain( int q, double& V0, int p );
    bool chainVolumeOf( int q, int j, double& V, int p );
    void reactantWork( int p, double TC, double P, const char* dckey );
    double dataPressure( double TC, double Pr, char CF );
    void addConstantVolume( int q, double V, double Pfrom );
    bool storedReactionDelta( int q, int col, double& dX, int p );
    void reactantAtTr( int q, int j, int p, const char* dckey );
    static bool sameReference( double TC1, double P1, double TC2, double P2 );
    void PronsPrep( const char *key );
void PronsPrepOH( const char *key, int nICs, short *listAN );   // added by TW 28.03.2008 
void calc_r_MRB( int q, int p, int CE, int CV );
int MRBcalc ( double TK, double *H2Oprop, double *MRBcoef, double *ReactProp );

void calc_r_FMD( int q, int p, int CE, int CV ); // added by TW 29.01.2008
int MFDcalc ( double TK, double *H2Oprop, double *MFDcoef, double *ReactProp );

public:

    static TReacDC* pm;

    REACDC *rcp;

    TReacDC( uint nrt );

    const char* GetName() const override
    {
        return "ReacDC";
    }

    bool firstRc() const
    {
        return rcp==&rc[0];
    }
    void ods_link( int i=0) override;
    bool ods_check(int i=0) override;
    void dyn_set( int i=0) override;
    void dyn_kill( int i=0) override;
    void dyn_new( int i=0) override;
    void set_def( int i=0) override;
    bool check_input( const char *key, int level=1 ) override;

    void RecInput( const char *key ) override;
    void MakeQuery() override;
    int RecBuild( const char *key, int mode = VF_UNDEF ) override;
    void RecCalc( const char* key ) override;
    void TryRecInp( const char *key, time_t& time_s, int q , bool save = true ) override;
    //void CmHelp();
    const char* GetHtml() override;

    void RCthermo( int q, int p );

    void CopyRecords( const char * prfName, TCIntArray& cnt,
    elmWindowData el_data, rdSetupData st_data, std::set<std::string>& SDlist );

    QJsonArray all_to_thermofun(QJsonArray &subsArray);
    /// Keys of all the records, for the export to ThermoFun
    void thf_keys( TCStringArray& keys );
};

enum pardc_ndx {  /* indexes of work arrays?*/
    _Gs_,  /* Gs comp.reactions */
    _Hs_,  /* Hs  */
    _Ss_,  /* Ss  */
    _Cps_, /* Cps */
    _Vs_,  /* Vs  */
    _Zs_,  /* Z */
    _dGs_, /* delta Gs */
    _dHs_, /* delta Hs */
    _dSs_, /* delta Ss */
    _dCps_,/* delta Cps */
    _dVs_  /* delta Vs */
};

#endif    //  _m_reacdc_h

