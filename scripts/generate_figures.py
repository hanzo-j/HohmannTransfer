"""Reproduce the HohmannTransfer v0.7 scientific figures from raw CSV files.
Run: python scripts/generate_figures.py (from any working directory).
"""
from pathlib import Path
import argparse
import hashlib
import numpy as np
import pandas as pd
import matplotlib
matplotlib.use('Agg')
import matplotlib.pyplot as plt
from matplotlib.colors import LogNorm

AU = 149597870700.0
MU = 1.32712440018e20
DAY = 86400.0
PLANETS = ['Mercury', 'Venus', 'Earth', 'Mars', 'Jupiter', 'Saturn', 'Uranus', 'Neptune']
RADII = dict(zip(PLANETS, [.387, .723, 1., 1.524, 5.2, 9.58, 19.2, 30.05]))
FILES = {
    'baseline': 'validation/baseline.csv',
    'convergence': 'convergence/earth_mars.csv',
    'magnitude': 'sensitivity/burn_magnitude.csv',
    'angle': 'sensitivity/burn_angle.csv',
    'phase': 'sensitivity/phase_offset.csv',
    'coupled': 'sensitivity/coupled_burn.csv',
    'planetary': 'planetary/all_transfers.csv',
}
COUNTS = {'baseline': 2, 'convergence': 14, 'magnitude': 41, 'angle': 61,
          'phase': 61, 'coupled': 2501, 'planetary': 56}


def require(condition, message):
    if not condition:
        raise ValueError(message)


def check_close(actual, expected, label, rtol=1e-12, atol=1e-12):
    require(np.allclose(actual, expected, rtol=rtol, atol=atol), label)


def load_data(data_dir):
    tables, hashes = {}, {}
    for key, relative in FILES.items():
        path = data_dir / relative
        table = pd.read_csv(path, float_precision='round_trip')
        require(len(table) == COUNTS[key], f'{path}: unexpected record count')
        expected_columns = {'baseline':17,'convergence':12,'magnitude':19,'angle':19,'phase':19,'coupled':22,'planetary':28}
        require(len(table.columns) == expected_columns[key], f'{path}: unexpected column count')
        require(not table.duplicated().any(), f'{path}: duplicate rows')
        numeric = table.select_dtypes(include='number')
        require(not np.isinf(numeric.to_numpy()).any(), f'{path}: infinite value')
        # The first convergence order is undefined by construction.
        allowed = table.isna()
        if key == 'convergence':
            for col in ['observed_position_order', 'observed_velocity_order']:
                require(pd.isna(table.iloc[0][col]), f'{col}: first order must be empty')
                allowed.loc[table.index[0], col] = False
        require(not allowed.any().any(), f'{path}: unexpected missing value')
        tables[key] = table
        hashes[key] = hashlib.sha256(path.read_bytes()).hexdigest()
    return tables, hashes


def regression(x, y):
    """Fit log10(y) = q log10(x) + b and calculate R squared."""
    x, y = np.log10(x), np.log10(y)
    q, b = np.polyfit(x, y, 1)
    fitted = q*x + b
    r2 = 1 - np.sum((y-fitted)**2)/np.sum((y-y.mean())**2)
    return q, 10**b, r2


def verify(t, hashes):
    lines = ['HohmannTransfer v0.7 — dataset verification', '',
             'Raw inputs (record counts and SHA-256):']
    for key in FILES:
        lines.append(f'  {FILES[key]}: {len(t[key])} | {hashes[key]}')
    c = t['convergence'].sort_values('trial')
    check_close(c.time_step_s, 172800 / 2.**np.arange(14), 'Convergence timestep grid')
    check_close(c.elapsed_time_days, c.elapsed_time_days.iloc[0], 'Convergence elapsed times')
    for error, order in [('position_error_km','observed_position_order'),
                         ('velocity_error_km_s','observed_velocity_order')]:
        e = c[error].to_numpy()
        require((e > 0).all(), f'{error}: nonpositive value')
        check_close(c[order].iloc[1:], np.log2(e[:-1]/e[1:]), f'{order}: mismatch')
        q, coeff, r2 = regression(c.time_step_s.iloc[:6], e[:6])
        idx = c[error].idxmin()
        lines.append(f'{error}: first-six fit q={q:.9g}, C={coeff:.9g}, R^2={r2:.9g}; minimum={c.loc[idx,error]:.9g} at {c.loc[idx,"time_step_s"]:.9g} s')
    b = t['baseline']
    require(set(b.termination_reason) == {'Nominal time reached','Closest approach detected'}, 'Baseline termination reasons')
    nominal = b.loc[b.burn_multiplier == 1].iloc[0]
    check_close(nominal.final_separation_km, t['magnitude'].loc[t['magnitude'].burn_percent == 100,'nominal_separation_km'], 'Baseline nominal separation')
    for key, col, expected in [('magnitude','burn_percent',range(80,121)),('angle','angle_deg',range(-30,31)),('phase','offset_deg',range(-30,31))]:
        d=t[key]
        require(sorted(d[col]) == list(expected), f'{key}: incomplete grid')
        require((d.search_termination_reason == 'Closest approach detected').all(), f'{key}: search termination')
        lines.append(f'{key}: first-search minimum greater than nominal arrival: {(d.search_minimum_separation_km > d.nominal_separation_km).sum()}')
    phase=t['phase']
    expected=2*1.524*AU/1000*np.abs(np.sin(np.deg2rad(phase.offset_deg)/2))
    discrepancy=np.abs(phase.nominal_separation_km-expected)
    require(discrepancy.max() < 1e-3, 'Phase chord discrepancy exceeds 1 m')
    lines.append(f'Phase chord maximum absolute discrepancy: {discrepancy.max()*1e6:.9g} mm')
    a=t['angle'].set_index('angle_deg').sort_index()
    for col in ['semi_major_axis_AU','eccentricity','periapsis_AU','apoapsis_AU']:
        diff=np.max(np.abs(a[col].to_numpy()-a[col].to_numpy()[::-1]))
        require(diff < 1e-10, f'Burn angle symmetry: {col}')
        lines.append(f'Opposite-angle max difference, {col}: {diff:.9g}')
    g=t['coupled']
    expected_pairs={(k,a) for k in range(80,121) for a in range(-30,31)}
    require(set(zip(g.burn_percent,g.burn_angle_deg)) == expected_pairs, 'Coupled grid incomplete')
    require((g.search_termination_reason == 'Closest approach detected').all(), 'Coupled search termination')
    fields=['nominal_separation_km','search_minimum_separation_km','search_minimum_time_days','search_minimum_relative_velocity_km_s','eccentricity']
    for sl, ref, key1, key2 in [(g[g.burn_angle_deg == 0],t['magnitude'],'burn_percent','burn_percent'),(g[g.burn_percent == 100],t['angle'],'burn_angle_deg','angle_deg')]:
        for col in fields:
            check_close(sl.sort_values(key1)[col], ref.sort_values(key2)[col], f'Coupled cross-section: {col}')
    lines.append(f'Coupled grid: {len(g)} configurations; both cross-sections pass; first-search minimum greater than nominal: {(g.search_minimum_separation_km > g.nominal_separation_km).sum()}')
    lines.append(f'Coupled integration steps: {int(g.nominal_step_count.sum()+g.search_step_count.sum())}')
    d=t['planetary']
    require(set(zip(d.departure,d.destination)) == {(a,b) for a in PLANETS for b in PLANETS if a != b}, 'Planetary grid incomplete')
    require((d.termination_reason == 'Nominal time reached').all(), 'Planetary termination')
    r1=d.departure.map(RADII).to_numpy()*AU
    r2=d.destination.map(RADII).to_numpy()*AU
    duration=np.pi*np.sqrt(((r1+r2)/2)**3/MU)/DAY
    dv1=np.sqrt(MU/r1)*(np.sqrt(2*r2/(r1+r2))-1)/1000
    dv2=np.sqrt(MU/r2)*(1-np.sqrt(2*r1/(r1+r2)))/1000
    for col, expected in [('departure_radius_AU',r1/AU),('destination_radius_AU',r2/AU),('analytical_transfer_time_days',duration),('numerical_elapsed_time_days',duration),('departure_delta_v_km_s',dv1),('arrival_delta_v_km_s',dv2),('total_delta_v_km_s',np.abs(dv1)+np.abs(dv2)),('eccentricity',np.abs(r2-r1)/(r1+r2))]:
        check_close(d[col],expected,f'Planetary analytical check: {col}')
    check_close(d.step_count,np.ceil(d.analytical_transfer_time_days*DAY/d.time_step_s),'Planetary step counts',rtol=0,atol=0)
    reverse=d.set_index(['destination','departure']).reindex(pd.MultiIndex.from_frame(d[['departure','destination']]))
    for col in ['total_delta_v_km_s','eccentricity','analytical_transfer_time_days']:
        check_close(d[col],reverse[col],f'Reverse symmetry: {col}')
    check_close(d.departure_delta_v_km_s,-reverse.arrival_delta_v_km_s,'Reversed impulses')
    lines.append(f'Planetary analytical checks and reverse symmetry pass; steps: {int(d.step_count.sum())}')
    lines.append(f'Largest relative position error: {d.relative_position_error.max():.9g}')
    lines.append(f'Largest relative energy error: {d.max_relative_energy_error.max():.9g}')
    lines.append(f'Experiment records: {sum(map(len,t.values()))}; simulations: {sum(map(len,t.values()))+sum(len(t[k]) for k in ["magnitude","angle","phase","coupled"])}')
    lines += ['', 'Notes: first-encounter search is not a global minimum search.',
              'Regression uses trials 1–6, chosen as the truncation-dominated regime.',
              'These checks validate exported data consistency, not physical realism or every intermediate state.']
    return '\n'.join(lines)+'\n'


def save(fig, out, name):
    fig.savefig(out / f'{name}.svg', bbox_inches='tight', metadata={'Date': None})
    plt.close(fig)


def make_figures(t, out):
    plt.rcParams.update({'font.size': 10, 'axes.spines.top': False,
                         'axes.spines.right': False, 'svg.fonttype': 'path',
                         'svg.hashsalt': 'hohmann-v07'})
    c=t['convergence'].sort_values('time_step_s',ascending=False)
    h=c.time_step_s.to_numpy()
    for col, label, name in [('position_error_km','Terminal position error (km)','convergence_position'),('velocity_error_km_s','Terminal velocity error (km/s)','convergence_velocity')]:
        fig,ax=plt.subplots(figsize=(6.5,4.1),layout='constrained')
        y=c[col].to_numpy(); q,C,r2=regression(h[:6],y[:6])
        ax.loglog(h,y,'o-',label='Measured RK4 error')
        ax.loglog(h[:6],C*h[:6]**q,'--',label=f'Fit, trials 1–6 (q = {q:.4f})')
        ax.loglog(h[:6],y[0]*(h[:6]/h[0])**4,':',label='Fourth-order reference')
        idx=y.argmin(); ax.annotate(f'Minimum: {h[idx]:g} s',(h[idx],y[idx]),xytext=(-10,15),textcoords='offset points',ha='right',arrowprops={'arrowstyle':'-', 'lw':.7})
        ax.set(xlabel='Integration time step (s)',ylabel=label)
        ax.grid(True,which='major',alpha=.25); ax.legend(); save(fig,out,name)
    fig,ax=plt.subplots(figsize=(6.5,4.1),layout='constrained')
    for col,label in [('max_relative_energy_error','Specific energy'),('max_relative_momentum_error','Specific angular momentum')]:
        ax.loglog(h,c[col],'o-',label=label)
    ax.set(xlabel='Integration time step (s)',ylabel='Maximum relative conservation error');ax.grid(alpha=.25);ax.legend();save(fig,out,'convergence_invariants')
    for key,x,label in [('magnitude','burn_percent','Departure burn magnitude (%)'),('angle','angle_deg','Burn direction (°)'),('phase','offset_deg','Planetary phase offset (°)')]:
        d=t[key].sort_values(x); fig,ax=plt.subplots(figsize=(6.5,4.1),layout='constrained')
        ax.plot(d[x],d.nominal_separation_km/1e6,label='Nominal arrival')
        ax.plot(d[x],d.search_minimum_separation_km/1e6,label='First-encounter search minimum')
        if key=='phase':
            ax.plot(d[x],2*1.524*AU/1e9*np.abs(np.sin(np.deg2rad(d[x])/2)),':',label='Analytical chord')
        ax.set(xlabel=label,ylabel='Separation (million km)'); ax.grid(alpha=.25);ax.legend();save(fig,out,'sensitivity_'+key)
        fig,ax=plt.subplots(figsize=(6.5,4.1),layout='constrained')
        ax.plot(d[x],d.search_minimum_time_days,'o-',markersize=2,label='First-encounter search minimum')
        ax.axhline(d.nominal_time_days.iloc[0],linestyle='--',label='Nominal arrival')
        ax.set(xlabel=label,ylabel='Elapsed time (days)');ax.grid(alpha=.25);ax.legend();save(fig,out,'sensitivity_'+key+'_time')
    g=t['coupled']; burns=np.arange(80,121); angles=np.arange(-30,31)
    for col,label,name,factor,log in [('nominal_separation_km','Separation (million km)','coupled_nominal_separation',1e6,False),('search_minimum_separation_km','Separation (km, log scale; clipped below 10,000 km)','coupled_first_encounter_separation',1,True),('search_minimum_time_days','Elapsed time (days)','coupled_encounter_time',1,False),('search_minimum_relative_velocity_km_s','Relative speed (km/s)','coupled_encounter_velocity',1,False)]:
        z=g.pivot(index='burn_angle_deg',columns='burn_percent',values=col).reindex(index=angles,columns=burns).to_numpy()/factor
        fig,ax=plt.subplots(figsize=(7.4,4.9),layout='constrained')
        kw={'norm':LogNorm(vmin=1e4,vmax=max(1e4*1.01,np.max(z)))} if log else {}
        mesh=ax.pcolormesh(burns,angles,z,shading='nearest',**kw)
        fig.colorbar(mesh,ax=ax,label=label,extend='min' if log else 'neither')
        ax.set(xlabel='Departure burn magnitude (%)',ylabel='Burn angle (°)');save(fig,out,name)
    d=t['planetary']
    for col,label,name,factor,log,fmt in [('total_delta_v_km_s','Total Δv (km/s)','planetary_delta_v',1,False,'.2f'),('analytical_transfer_time_days','Duration (years, log scale)','planetary_duration',365.25,True,'.2f'),('relative_position_error','Relative position error (log scale)','planetary_relative_error',1,True,'.1e')]:
        z=d.pivot(index='departure',columns='destination',values=col).reindex(index=PLANETS,columns=PLANETS).to_numpy()/factor
        fig,ax=plt.subplots(figsize=(7.6,6.1),layout='constrained')
        norm=LogNorm(vmin=np.nanmin(z),vmax=np.nanmax(z)) if log else None
        im=ax.imshow(z,norm=norm);fig.colorbar(im,ax=ax,label=label,shrink=.83)
        ax.set_xticks(range(8),PLANETS,rotation=40,ha='right');ax.set_yticks(range(8),PLANETS);ax.set(xlabel='Destination',ylabel='Departure')
        for i,j in np.ndindex(z.shape):
            v=z[i,j]
            if np.isfinite(v):
                rgba=im.cmap(im.norm(v)); luminance=np.dot(rgba[:3],[.2126,.7152,.0722])
                ax.text(j,i,format(v,fmt),ha='center',va='center',fontsize=8,color='black' if luminance>.52 else 'white')
            else: ax.text(j,i,'—',ha='center',va='center',color='gray')
        save(fig,out,name)


def main():
    root=Path(__file__).resolve().parents[1]
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data-dir',type=Path,default=root/'data')
    parser.add_argument('--output-dir',type=Path,default=root/'report'/'figures')
    args=parser.parse_args()
    t,hashes=load_data(args.data_dir)
    summary=verify(t,hashes)
    args.output_dir.mkdir(parents=True,exist_ok=True)
    make_figures(t,args.output_dir)
    (args.output_dir/'validation_summary.txt').write_text(summary,encoding='utf-8')
    print(summary)
    print(f'Figures written to {args.output_dir}')

if __name__=='__main__':
    main()
