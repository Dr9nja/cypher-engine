print("Lua script loaded with buttons")

local clicks = 0

buttons = {
    ["new-project"] = function()
        clicks = clicks + 1

        print("Lua clicks made: "..clicks)

        local counter = ui:FindByID("click-count")
        if counter then
            counter.text = "Clicks "..clicks
        else
            print("counter returned nil")
        end
    end
}