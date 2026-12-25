"""status.py: a bar that sleeps while the status client floods it, then reads everything.
Its standard input is dwl's status pipe; one line of result goes to the file $OUT."""
import os
import re
import signal
import subprocess
import time

client = subprocess.Popen([os.environ['TESTS'] + '/out/status'], stdout=subprocess.PIPE)
client.stdout.readline()  # it has sent everything
data, end = b'', time.time() + 1.5
os.set_blocking(0, False)
while time.time() < end:
    try:
        data += os.read(0, 65536)
    except BlockingIOError:
        time.sleep(.01)
line = re.compile(rb'HEADLESS-\d (title|appid|fullscreen|floating|selmon|tags|layout) '
                  rb'(T\d{3}x*a*|FINAL|a*|[\d ]*|\S{1,16})|visible( a+| broken)*')
torn = [x for x in data.split(b'\n')[:-1] if not line.fullmatch(x)]
with open(os.environ['OUT'], 'w') as f:
    print(f"{data.count(b'visible')} updates, {len(torn)} torn lines, last title",
          'arrived' if b'title FINAL' in data else 'LOST', file=f)
os.kill(os.getppid(), signal.SIGTERM)
