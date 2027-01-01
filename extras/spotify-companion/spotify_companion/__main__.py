"""Manual opt-in desktop launch; no account requests at startup."""
import argparse
from .core import Config, SpotifyCompanion, CompanionError
from .transport import OfficialHTTPS
from .web import LoopbackServer

def main():
    parser=argparse.ArgumentParser(description="Local Spotify remote-control companion; no playback or credentials stored.")
    parser.add_argument("--client-id",required=True,help="Public Client ID of your own Spotify developer app (not a secret or token)")
    parser.add_argument("--redirect-uri",required=True,help="Exact registered loopback URI, e.g. http://127.0.0.1:8765/callback")
    opts=parser.parse_args()
    try:
        config=Config(opts.client_id,opts.redirect_uri)
        c=SpotifyCompanion(config,OfficialHTTPS())
        with LoopbackServer(c) as server:
            print("Local only:",config.origin)
            print("Open this address yourself; no provider request until you choose authorization.")
            try:server.serve_forever()
            except KeyboardInterrupt:pass
            finally:c.disconnect()
    except CompanionError as e:parser.error(str(e))
    except OSError:parser.error("Could not bind the registered loopback port.")

if __name__=="__main__":main()
