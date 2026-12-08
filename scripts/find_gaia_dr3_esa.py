#!/usr/bin/env python3
import argparse
import logging
import re
import numpy as np
from astroquery.gaia import Gaia

logging.getLogger("astroquery").setLevel(logging.ERROR)
Gaia.MAIN_GAIA_TABLE = "gaiadr3.gaia_source"

CATALOG_SCHEMA = {
    "RA_ICRS":   ("ra", "deg", "F15.11"),
    "DE_ICRS":   ("dec", "deg", "F15.11"),
    "Source":    ("source_id", "   ", "I19"),
    "e_RA_ICRS": ("ra_error", "mas", "F7.4"),
    "e_DE_ICRS": ("dec_error", "mas", "F7.4"),
    "Plx":       ("parallax", "mas", "F9.4"),
    "e_Plx":     ("parallax_error", "mas", "F7.4"),
    "PM":        ("pm", "mas/yr", "F9.3"),
    "pmRA":      ("pmra", "mas/yr", "F9.3"),
    "e_pmRA":    ("pmra_error", "mas/yr", "F6.3"),
    "pmDE":      ("pmdec", "mas/yr", "F9.3"),
    "e_pmDE":    ("pmdec_error", "mas/yr", "F6.3"),
    "RUWE":      ("ruwe", "   ", "F7.3"),
    "FG":        ("phot_g_mean_flux", "e-/s", "F16.5"),
    "e_FG":      ("phot_g_mean_flux_error", "e-/s", "E11.4"),
    "Gmag":      ("phot_g_mean_mag", "mag", "F9.6"),
    "FBP":       ("phot_bp_mean_flux", "e-/s", "E11.4"),
    "e_FBP":     ("phot_bp_mean_flux_error", "e-/s", "E11.4"),
    "BPmag":     ("phot_bp_mean_mag", "mag", "F9.6"),
    "FRP":       ("phot_rp_mean_flux", "e-/s", "E11.4"),
    "e_FRP":     ("phot_rp_mean_flux_error", "e-/s", "E11.4"),
    "RPmag":     ("phot_rp_mean_mag", "mag", "F9.6"),
    "BP-RP":     ("bp_rp", "mag", "F9.6"),
    "RV":        ("radial_velocity", "km/s", "F7.2"),
    "e_RV":      ("radial_velocity_error", "km/s", "F5.2"),
    "Vbroad":    ("vbroad", "km/s", "F8.4"),
    "GRVSmag":   ("grvs_mag", "mag", "F9.6"),
    "QSO":       ("in_qso_candidates", "   ", "I1"),
    "Gal":       ("in_galaxy_candidates", "   ", "I1"),
    "NSS":       ("non_single_star", "   ", "I1"),
    "XPcont":    ("has_xp_continuous", "   ", "I1"),
    "XPsamp":    ("has_xp_sampled", "   ", "I1"),
    "RVS":       ("has_rvs", "   ", "I1"),
    "EpochPh":   ("has_epoch_photometry", "   ", "I1"),
    "EpochRV":   ("has_epoch_rv", "   ", "I1"),
    "MCMCGSP":   ("has_mcmc_gspphot", "   ", "I1"),
    "MCMCMSC":   ("has_mcmc_msc", "   ", "I1"),
    "And":       ("in_andromeda_survey", "   ", "I1"),
    "Teff":      ("teff_gspphot", "K", "F7.1"),
    "logg":      ("logg_gspphot", "[cm/s2]", "F7.4"),
    "[Fe/H]":    ("mh_gspphot", "[-]", "F7.4"),
    "Dist":      ("distance_gspphot", "pc", "F10.4"),
    "A0":        ("azero_gspphot", "mag", "F7.4"),
    "HIP":       ("hip_original_ext_source_id", "   ", "I6"),
    "PS1":       ("ps1_original_ext_source_id", "   ", "I18"),
    "SDSS13":    ("sdss13_ext_source_id", "   ", "I19"),
    "SKYM2":     ("skym2_original_ext_source_id", "   ", "I9"),
    "TYC2":      ("tyc2_original_ext_source_id", "   ", "a12"),
    "URAT1":     ("urat1_original_ext_source_id", "   ", "a15"),
    "AllWISE":   ("allwise_original_ext_source_id", "   ", "a19"),
    "APASS9":    ("apass9_original_ext_source_id", "   ", "I8"),
    "GSC23":     ("gsc23_original_ext_source_id", "   ", "a10"),
    "RAVE5":     ("rave5_original_ext_source_id", "   ", "a16"),
    "2MASS":     ("twomass_original_ext_source_id", "   ", "a17"),
    "RAVE6":     ("rave6_original_ext_source_id", "   ", "a21"),
    "RAJ2000":   ("COALESCE(COORD1(EPOCH_PROP_POS(ra, dec, parallax, pmra, pmdec, radial_velocity, 2016.0, 2000.0)), ra)", "deg", "F15.11"),
    "DEJ2000":   ("COALESCE(COORD2(EPOCH_PROP_POS(ra, dec, parallax, pmra, pmdec, radial_velocity, 2016.0, 2000.0)), dec)", "deg", "F15.11"),
}

def parse_fortran(ftype):
    m = re.match(r"^([FIEA])(\d+)(?:\.(\d+))?$", ftype, re.IGNORECASE)
    if not m:
        return "A", 12, 0
    return m.group(1).upper(), int(m.group(2)), int(m.group(3) or 0)

def format_strict_fortran(val, ftype):
    kind, width, dec = parse_fortran(ftype)
    is_missing = (
        np.ma.is_masked(val)
        or val is None
        or (isinstance(val, (float, np.floating)) and np.isnan(val))
    )
    if is_missing:
        if kind in ("I", "F", "E"):
            val = 0
        else:
            return " " * width

    if kind == "I":
        s = f"{int(val):{width}d}"
    elif kind == "F":
        s = f"{float(val):{width}.{dec}f}"
    elif kind == "E":
        s = f"{float(val):{width}.{dec}E}"
    elif kind == "A":
        s = f"{str(val):<{width}}"
    else:
        s = str(val)

    if len(s) > width:
        s = s[:width]
    elif len(s) < width:
        s = s.rjust(width) if kind in ("I", "F", "E") else s.ljust(width)
    return s

def main():
    parser = argparse.ArgumentParser(description="Substitut exact a find_gaia_dr3.py")
    parser.add_argument("-m",		type=int,		default=5000)
    parser.add_argument("-r",		type=float,		required=True)
    parser.add_argument("--add",	type=str,		default="RAJ2000,DEJ2000,Source,Gmag")
    parser.add_argument("--Gmag",	type=str,		default=None)
    parser.add_argument("--sep",	type=str,		default="\t")
    parser.add_argument("ra",		type=float)
    parser.add_argument("dec",		type=float)
    args = parser.parse_args()

    sep = " " if args.sep == " " else "\t"

    cols = []
    for c in args.add.split(","):
        c = c.strip()
        if c and c not in cols:
            cols.append(c)

    select_parts = []
    for col in cols:
        expr, _, _ = CATALOG_SCHEMA.get(col, (col, "   ", "a15"))
        select_parts.append(f'{expr} AS "{col}"')

    where_gmag = ""
    if args.Gmag:
        cond = args.Gmag.strip().strip('"').strip("'")
        if re.match(r"^(<=|>=|<|>|=)\s*\d+(\.\d+)?$", cond):
            where_gmag = f"AND phot_g_mean_mag {cond}"

    radius_deg = args.r / 3600.0
    query = f"""
    SELECT TOP {args.m}
        {', '.join(select_parts)}
    FROM gaiadr3.gaia_source
    WHERE 1 = CONTAINS(
        POINT('ICRS', ra, dec),
        CIRCLE('ICRS', {args.ra}, {args.dec}, {radius_deg})
    )
    {where_gmag}
    """

    job = Gaia.launch_job_async(query, verbose=False)
    table = job.get_results()

    print("-" * 79)
    print(f"#--- Gaia DR3 (I/355) - {len(table)} rows")

    headers, units, dashes = [], [], []
    for c in cols:
        _, unit, ftype = CATALOG_SCHEMA.get(c, (c, "   ", "a15"))
        if unit == "---":
            unit = "   "
        _, w, _ = parse_fortran(ftype)
        headers.append(f"{c:<{w}}"[:w])
        units.append(f"{unit:<{w}}"[:w])
        dashes.append("-" * w)

    print(sep.join(headers))
    print(sep.join(units))
    print(sep.join(dashes))

    for row in table:
        line_vals = []
        for c in cols:
            _, _, ftype = CATALOG_SCHEMA.get(c, (c, "   ", "a15"))
            line_vals.append(format_strict_fortran(row[c], ftype))
        print(sep.join(line_vals))

    print("#END#")

if __name__ == "__main__":
    main()
