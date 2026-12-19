from pathlib import Path
import sys,csv,statistics
from collections import defaultdict
dest=Path(sys.argv[1])
summary=[]
for table in ['image-vulkan','repeat-vulkan','image-raster','image-compute']:
  rows=list(csv.DictReader((dest/(table+'.csv')).open()))
  groups=defaultdict(list)
  for row in rows:groups[row['run'].rsplit('-',1)[-1],row['phase'],row['region']].append(row)
  for (tag,phase,r),samples in groups.items():
    def avg(key):return round(statistics.mean(float(x[key]) for x in samples if x[key]),6)
    summary.append(dict(group=table,run=tag,phase=phase,region=r,**{key:avg(key) for key in list(rows[0])[5:]}))
with (dest/'quality-summary.csv').open('w',newline='') as stream:
  w=csv.DictWriter(stream,list(summary[0]),lineterminator='\n')
  w.writeheader()
  w.writerows(summary)
