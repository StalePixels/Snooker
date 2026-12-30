-- A player for test/next/games.py. It writes the state each time that the program waits for
-- a choice, and then makes one, from a random number with a fixed seed.
local mem, at, out, press, hex = ...
local seed, shots, reds = os.getenv("SN_BOT"):match("(%d+) (%d+) (%d+)")
seed, shots, reds = tonumber(seed), tonumber(shots), tonumber(reds)
local x = seed * 7919 + 1
local function random(n)
    x = (x * 1103515245 + 12345) & 0x7fffffff
    return (x >> 12) % n
end
local r8 = function(n, k) return mem:read_u8(at[n] + (k or 0)) end
local function state(what)
    out:write("D ", what, " ", hex(at.balls, 198), " ", hex(at.scores, 2), " ", r8("who"), " ", r8("ball_on"), " ", r8("any_colour"), " ",
        r8("foul"), " ", r8("points"), " ", r8("this_break"), " ", r8("goes"), "\n")
end
local PLACE, SELECT, AIM, POWER, SHOT, ASK, OVER = 1, 2, 3, 4, 5, 6, 7
local hold, release_at, done, first, age, wait = 0, 0, 0, true, 0, 0
return function()
    local doing = r8("doing")
    age = age + 1
    if wait > 0 then
        wait = wait - 1
        if wait == 0 then press("") end
        return
    end
    if doing == PLACE then
        state("place")
        mem:write_u8(at.aim_x, 45 + random(8)); mem:write_u8(at.aim_y, 40 + random(20))
        out:write("C place ", r8("aim_x"), " ", r8("aim_y"), "\n")
        press("0"); wait = 3
    elseif doing == SELECT then
        state("select")
        local k = random(6)
        mem:write_u8(at.ball_on, 2 + k)
        out:write("C select ", 2 + k, "\n")
        press("0"); wait = 3
    elseif doing == AIM then
        if first and reds < 15 then         -- fewer reds, so that the game ends
            for n = 7 + reds, 21 do mem:write_u8(at.balls + 9 * n + 8, 255) end
        end
        if first and reds == 0 then         -- only the black one is left, near a pocket
            for n = 1, 5 do mem:write_u8(at.balls + 9 * n + 8, 255) end
            mem:write_u8(at.balls + 54, 225); mem:write_u8(at.balls + 55, 87)
        end
        first = false
        state("aim")
        if done == shots then return true end
        done = done + 1
        if r8("foul") ~= 0 and random(4) == 0 then
            out:write("C pass\n"); press("3"); wait = 3
            return
        end
        local on, best = r8("ball_on"), {}
        for n = 1, 21 do
            if mem:read_u8(at.kind + n) == on and mem:read_u8(at.balls + 9 * n + 8) ~= 255 then best[#best + 1] = n end
        end
        local n = #best > 0 and best[1 + random(#best)] or 6
        local ax = math.max(8, math.min(233, mem:read_u8(at.balls + 9 * n) + random(3) - 1))
        local ay = math.max(3, math.min(93, mem:read_u8(at.balls + 9 * n + 1) + random(3) - 1))
        mem:write_u8(at.aim_x, ax); mem:write_u8(at.aim_y, ay)
        press("0"); hold = 5 + random(150)
        if random(3) == 0 then press("0" .. ("6789"):sub(1 + random(4)):sub(1, 1)) end
        age = 0
    elseif doing == POWER then
        if age > hold then press("") end
    elseif doing == SHOT and hold > 0 then
        hold = 0
        out:write("C shot ", r8("aim_x"), " ", r8("aim_y"), " ", r8("power"), " ", P.spin_x or 0, " ", P.spin_y or 0, "\n")
    elseif doing == ASK then
        local yes = random(2) == 0
        out:write("C ask ", yes and "yes" or "no", "\n")
        press(yes and "Y" or "N"); wait = 3
    elseif doing == OVER then
        state("over")
        return true
    end
    if doing == POWER then P.spin_x, P.spin_y = r8("spin_x"), r8("spin_y") end
end
