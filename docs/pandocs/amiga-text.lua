function Header(h)
    local title = pandoc.utils.stringify(h.content)
    local ch = h.level <= 2 and "=" or "-"

    return pandoc.Para({
        pandoc.Str(title),
        pandoc.LineBreak(),
        pandoc.Str(string.rep(ch, #title))
    })
end