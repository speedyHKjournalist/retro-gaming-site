# Import inside the site's static file handler.
@remaple path /ReMaple.html /remaple/*
header @remaple {
    Cross-Origin-Opener-Policy same-origin
    Cross-Origin-Embedder-Policy require-corp
    Cache-Control no-cache
}
header /remaple/*.mjs Content-Type text/javascript
@legacyMaple {
    path /game.html
    query id=maplestory
}
redir @legacyMaple /ReMaple.html 302
