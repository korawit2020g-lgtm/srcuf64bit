"""Stage exact planned assets in our isolated editor and write a render queue."""
import argparse
import json
import shutil
from pathlib import Path
from ConvertInterAssetUpdate import sha, safe

ROOT=Path(__file__).resolve().parents[1]
AUDIT=ROOT/'test-results/InterItemSets-Repair-20261030-02'
RUNTIME=ROOT/'_ItemTest'


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--smoke',action='store_true')
    args=parser.parse_args()
    plan=json.loads((AUDIT/'SetPlan.json').read_text(encoding='utf-8'))
    nodes={n['key']:n for n in plan['assets']}
    unique={n['path'].lower():n for n in plan['assets']}
    for n in unique.values():
        source=Path(n['file'])
        if sha(source.read_bytes())!=n['sha256']:
            raise ValueError('Planned input changed')
        target=RUNTIME/safe(n['path']);target.parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(source,target)
        if sha(target.read_bytes())!=n['sha256']:
            raise ValueError('Editor runtime staging changed asset bytes')
    original=json.loads((ROOT/'test-results/InterItemSets-20261030-01/SetPlan.json').read_text(encoding='utf-8'))
    original_review={s['number'] for s in original['sets'] if s['status']=='NeedsReview'}
    mapping={}
    for s in plan['sets']:
        if s['number'] not in original_review:continue
        for key in s['closure']:
            n=nodes[key]
            if Path(n['path']).suffix.lower() in ('.cps','.aps','.vps'):
                name=Path(n['path']).name
                mapping.setdefault(name,{'path':n['path'],'sets':[],'sha256':n['sha256']})['sets'].append(s['number'])
    names=['m_ryg_labubu3_2.cps'] if args.smoke else sorted(mapping,key=str.lower)
    (RUNTIME/'codex_asset_list.txt').write_text('\n'.join(names)+'\n',encoding='ascii')
    (AUDIT/'RenderTestMap.json').write_text(json.dumps({'originalReviewSets':sorted(original_review),'pieces':mapping,
                                                     'plannedQueue':names,'smoke':args.smoke,
                                                     'runtimeAssetsHashVerified':len(unique)},indent=2),encoding='utf-8')
    print('STAGED',len(unique),'PIECE_TESTS',len(names),'ORIGINAL_REVIEW_SETS',len(original_review),flush=True)


if __name__=='__main__':main()
