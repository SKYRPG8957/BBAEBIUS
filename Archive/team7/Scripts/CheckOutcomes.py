"""Independent checks of possible outcomes. No rates, no time-of-death predictions."""
from pathlib import Path
import csv
import io
import sys
import zipfile
from collections import Counter

for name in ['CRSS2023CSV','FARS2023NationalCSV']:
    with zipfile.ZipFile(Path(sys.argv[1])/(name+'.zip')) as z:
        with z.open(name+'/person.csv') as raw:
            states, observations = Counter(), Counter()
            for row in csv.DictReader(io.TextIOWrapper(raw,encoding='latin1',newline='')):
                states[row['INJ_SEVNAME']]+=1
                if row['INJ_SEVNAME']=='Fatal Injury (K)':
                    observations[row.get('DOANAME','Not collected')]+=1
            assert all(states[k] for k in ('No Apparent Injury (O)','Possible Injury (C)',
                        'Suspected Minor Injury (B)','Suspected Serious Injury (A)','Fatal Injury (K)'))
            if name.startswith('FARS'):
                assert observations['Died at Scene'] and observations['Died En Route']
            print(name,sum(states.values()),'outcome classes OK')
