function codex
    if command -q agentdeck
        command agentdeck codex -- $argv
    else
        command codex --no-daemon $argv
    end
end
