--Template Cypher Engine file ;3
--Basic Template

local clicks = 0

buttons = {
    ["click-me"] = function ()
        clicks = clicks + 1

        local click_counter = ui:FindByID("click-count")
        if click_counter then
            click_counter.text = "Clicks: " .. clicks
        end
    end
}