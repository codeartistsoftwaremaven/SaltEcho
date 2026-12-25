"""Play from the opening preview to the arrival signal on an idle stream."""
from check_quarter import inspect, ioloop

if __name__=='__main__':
    ioloop.IOLoop.current().run_sync(lambda: inspect(berth=True))
