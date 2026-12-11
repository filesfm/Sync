#!/usr/bin/env python3
"""Serves a fake-but-real update feed for the autoupdate smoke test.

Points the in-app updater (OCC_UPDATE_URL) at this server instead of the real
production feed, while still offering the real latest GitHub Release asset, so
the app downloads and applies a genuine signed-nothing-faked installer.
Usage: update-feed-server.py <key> <version> [port]
"""

import sys
from http.server import BaseHTTPRequestHandler, HTTPServer

sys.path.insert(0, __file__.rsplit("/", 1)[0])
from package_versions import ASSET_NAME, REPO  # noqa: E402

DEFAULT_PORT = 8691


def feed_xml(key, version):
    asset = ASSET_NAME[key].format(version=version)
    download_url = f"https://github.com/{REPO}/releases/download/v{version}/{asset}"
    return (
        '<?xml version="1.0"?>\n'
        "<owncloudclient>"
        f"<version>{version}</version>"
        f"<versionstring>{version}</versionstring>"
        f"<downloadurl>{download_url}</downloadurl>"
        "</owncloudclient>"
    ).encode()


def make_handler(body):
    class Handler(BaseHTTPRequestHandler):
        def do_GET(self):  # noqa: N802 - BaseHTTPRequestHandler's naming
            self.send_response(200)
            self.send_header("Content-Type", "application/xml")
            self.send_header("Content-Length", str(len(body)))
            self.end_headers()
            self.wfile.write(body)

        def log_message(self, fmt, *args):
            sys.stderr.write("update-feed-server: " + (fmt % args) + "\n")

    return Handler


def main():
    if len(sys.argv) < 3:
        sys.exit("Usage: update-feed-server.py <key> <version> [port]")
    key, version = sys.argv[1], sys.argv[2]
    port = int(sys.argv[3]) if len(sys.argv) > 3 else DEFAULT_PORT
    body = feed_xml(key, version)
    server = HTTPServer(("127.0.0.1", port), make_handler(body))
    sys.stderr.write(f"update-feed-server: serving {key} {version} on :{port}\n")
    server.serve_forever()


if __name__ == "__main__":
    main()
