print("Lua script loaded with buttons")

local clicks = 0

buttons = {
    ["new-project"] = function()
        clicks = clicks + 1
        print("Lua clicks made: "..clicks)
    end
}