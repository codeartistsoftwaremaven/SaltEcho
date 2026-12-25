"""Reset an idle instance, then exercise the lateral limits, finds and lens."""
from check_quarter import inspect, ioloop

if __name__=='__main__':
    ioloop.IOLoop.current().run_sync(lambda: inspect(berth=True,field=True))
