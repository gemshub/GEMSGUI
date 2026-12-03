// reacdc-test: checks of the calculation of ReacDC records. It reads records of the default database, changes them in
// memory only, and compares the calculated values with the expected ones.
// Usage: reacdc-test -s <Resources dir> -u <user dir>
// The return code is the number of failed checks.
#include <cmath>
#include <cstring>
#include <iostream>
#include <memory>
#include <string>
#include <spdlog/fmt/fmt.h>
#include "visor.h"
#include "service.h"
#include "m_dcomp.h"
#include "m_reacdc.h"
#include "s_tpwork.h"
#include "GEMS3K/ms_multi.h"
#include "v_mod.h"
#include "v_object.h"

// The tests call protected functions of TReacDC. A pointer to the member is used: with a changed access level
// Visual C++ does not find the function.
struct ReacDCAccess: public TReacDC
{
    static void workNew() { ( pm->*( &ReacDCAccess::w_dyn_new ) )(); }
    static void workKill() { ( pm->*( &ReacDCAccess::w_dyn_kill ) )(); }
    static void recalc( const char* key ) { ( pm->*( &ReacDCAccess::Recalc ) )( 0, key ); }
    static void recalcSpecies() { ( pm->*( &ReacDCAccess::Recalc_rDCN ) )( 0. ); }
};

static int failed = 0;

static void check( const std::string& what, bool ok, const std::string& found )
{
    std::cout << ( ok ? "PASS  " : "FAIL  " ) << what << ": " << found << std::endl;
    if( !ok )
        failed++;
}

// The key of the first record of the module with this text in it (and this state, if given)
static std::string findKey( TCModule* mod, const std::string& text, char state = 0 )
{
    TCStringArray keys;
    TCIntArray files;
    rt[mod->rtNum()]->GetKeyList( "*", keys, files );
    for( const auto& k: keys )
        if( k.find( text ) != std::string::npos && ( !state || k[0] == state ) )
            return k;
    throw std::runtime_error( "no record " + text );
}

static REACDC* read( const std::string& text )
{
    TReacDC::pm->ods_link( 0 );
    TReacDC::pm->RecInput( findKey( TReacDC::pm, text ).c_str() );
    return TReacDC::pm->rcp;
}

static const TPWORK& calc( REACDC* r, double TC, double P )
{
    aW.ods_link( 0 );
    aW.set_zero( 0 );
    aW.twp->TC = TC;
    aW.twp->T = TC + C_to_K;
    aW.twp->P = P;
    aW.twp->Pst = r->Pst;
    aW.twp->TCst = r->TCst;
    aW.twp->RT = R_CONSTANT * aW.twp->T;
    TReacDC::pm->RCthermo( 0, 0 );
    return aW.WW(0);
}

// Calculates the record as the dialog does
static void recalc( REACDC* r )
{
    ReacDCAccess::workNew();
    ReacDCAccess::recalc( std::string( r->pstate, RE_RKLEN ).c_str() );
    ReacDCAccess::workKill();
}

template<class F> static void test( const std::string& what, F f )
{
    try { f(); }
    catch( TError& e ) { check( what, false, e.title + " " + e.mess ); }
    catch( std::exception& e ) { check( what, false, e.what() ); }
}

int main( int argc, char* argv[] )
{
    std::shared_ptr<TVisor> visor;
    try {
        visor = std::make_shared<TVisor>( argc, argv );
        pVisor = visor.get();
        pVisor->Setup();
        for( int irt: { int(RT_ICOMP), int(RT_DCOMP), int(RT_REACDC) } )
        {   // one database only: two databases can have records with the same key
            TCStringArray names = { "psinagra2020" };
            rt[irt]->OpenOnlyFromList( names );
        }
    }
    catch( TError& e ) { std::cerr << e.title << e.mess << "\n"; return 99; }

    const std::string aqu = "CaSO4(aq)", sol = "CaCO3(aragonite)";

    test( "dGr = const with log K only", [&]{
        auto* r = read( aqu );
        r->pct[1] = CTM_EK1;
        r->Hs[0] = r->Hs[1] = DOUBLE_EMPTY;
        r->Ss[0] = r->Ss[1] = FLOAT_EMPTY;
        const double expected = r->Ks[1] * ( r->TCst + C_to_K ) / ( 50. + C_to_K );
        const double lgK = calc( r, 50., 1. ).lgK;
        check( "dGr = const with log K only", fabs( lgK - expected ) < 1e-3, fmt::format( "log K {} expected {}", lgK, expected ) );
    });
    test( "K follows log K at high P", [&]{
        const auto& w = calc( read( sol ), 50., 500. );
        check( "K follows log K at high P", fabs( log10( w.K ) - w.lgK ) < 1e-6, fmt::format( "log10(K) {} log K {}", log10( w.K ), w.lgK ) );
    });
    test( "log K table with one pressure", [&]{
        static float T[2] = { 25.f, 100.f }, P[2] = { 100.f, 200.f }, K[2] = { 2.f, 3.f };
        auto* r = read( aqu );
        r->pct[1] = CTM_IKZ;
        r->nTp = 2; r->nPp = 1; r->TCint = T; r->Pint = P; r->logK = K;
        double lgK = 0.;
        std::string error;
        try { lgK = calc( r, 62.5, 150. ).lgK; }
        catch( TError& e ) { error = e.mess; }
        r->TCint = r->Pint = r->logK = nullptr;   // not the arrays of the record
        check( "log K table with one pressure", lgK > 2. && lgK < 3., fmt::format( "log K {} expected about 2.5 {}", lgK, error ) );
    });
    test( "dry reaction below 0 C", [&]{
        auto* r = read( sol );
        const std::string solid = findKey( TDComp::pm, "", CP_SOLID );
        for( int j=0; j<r->nDC-1; j++ )
        {
            memcpy( r->DCk[j], solid.c_str(), DC_RKLEN );
            r->rDC[j] = SRC_DCOMP;
        }
        const auto& w = calc( r, -10., 1. );
        check( "dry reaction below 0 C", std::isfinite( w.G ), fmt::format( "G {}", w.G ) );
    });
    test( "existing gas as the last component", [&]{
        auto* r = read( sol );
        const std::string gas = findKey( TDComp::pm, "", CP_GAS );
        memcpy( r->DCk[r->nDC-1], gas.c_str(), DC_RKLEN );
        r->rDC[r->nDC-1] = SRC_DCOMP;
        const auto& w = calc( r, 50., 10. );
        check( "existing gas as the last component", fabs( w.dV ) > 100., fmt::format( "dV {} with the gas {}", w.dV, gas ) );
    });
    test( "own volume of a solid", [&]{
        auto* r = read( sol );   // a solid with mode N and its own volume
        const double V = r->Vs[1];
        const double VN = calc( r, 50., 100. ).V;
        check( "own volume of a solid, mode N", r->pct[2] == CPM_OFF && fabs( VN - V ) < 1e-5, fmt::format( "V {} expected {}", VN, V ) );
        r->pct[2] = CPM_CON;
        r->Vs[0] += 1.f;         // the volume of the reaction now gives another volume
        const double VC = calc( r, 50., 100. ).V;
        check( "volume of the reaction, mode C", fabs( fabs( VC - V ) - 1. / fabs( r->scDC[r->nDC-1] ) ) < 1e-2,
               fmt::format( "V {} own V {}", VC, V ) );
    });
    test( "empty G at Tr, Pr", [&]{
        auto* r = read( aqu );
        const double G = r->Gs[1];
        r->Gs[1] = DOUBLE_EMPTY;
        const auto& w = calc( r, r->TCst, r->Pst );
        check( "empty G at Tr, Pr", fabs( w.G - G ) < 50., fmt::format( "G {} expected {}", w.G, G ) );
    });
    test( "dHr and dSr only", [&]{
        auto* r = read( aqu );
        const double H = r->Hs[1];
        ReacDCAccess::workNew();
        ReacDCAccess::recalc( std::string( r->pstate, RE_RKLEN ).c_str() );
        r->Gs[0] = r->Ks[0] = r->Ks[1] = DOUBLE_EMPTY;
        ReacDCAccess::recalcSpecies();
        ReacDCAccess::workKill();
        check( "dHr and dSr only", fabs( r->Hs[1] - H ) < 50., fmt::format( "H {} expected {}", r->Hs[1], H ) );
    });
    test( "empty Tr and Pr", [&]{
        auto* r = read( aqu );
        const double G = r->Gs[1];
        r->TCst = r->Pst = FLOAT_EMPTY;
        recalc( r );
        check( "empty Tr and Pr", fabs( r->Gs[1] - G ) < 50., fmt::format( "G {} expected {}", r->Gs[1], G ) );
    });
    test( "Tr of the reaction does not change a DComp", [&]{
        auto* r = read( aqu );
        const std::string key( r->DCk[0], DC_RKLEN );
        TDComp::pm->ods_link( 0 );
        TDComp::pm->RecInput( key.c_str() );
        const double G = TDComp::pm->dcp->Gs[0];
        r->TCst = 60.f;
        r->Gs[0] = r->Ks[0] = r->Ks[1] = DOUBLE_EMPTY;   // log K follows from dHr and dSr at the new Tr
        for( int j=1; j<r->nDC-1; j++ )   // the first reactant is the last one that is read
        {
            memcpy( r->DCk[j], key.c_str(), DC_RKLEN );
            r->rDC[j] = SRC_DCOMP;
        }
        recalc( r );
        check( "Tr of the reaction does not change a DComp", TDComp::pm->dcp->Gs[0] == G,
               fmt::format( "G {} expected {}", TDComp::pm->dcp->Gs[0], G ) );
    });
    std::cout << failed << " checks failed" << std::endl;
    std::_Exit( failed );
}
