// Shared by the production TitleScreen owner and its strict VC7 probe.
// The probe remains the canonical byte oracle for this source-shaped body.
struct TitleLastWordCommentFormat
{
    const char *format1;
    i32 args1[5];
    const char *format2;
    i32 args2[5];
};
C_ASSERT(sizeof(TitleLastWordCommentFormat) == 0x30);
extern TitleLastWordCommentFormat g_TitleLastWordCommentFormats[];
extern const char *g_TitleSpellDifficultyNames[];

#pragma var_order(spellCardNumber, i, totalAttempts, commentLine1, commentLine2)
void TitleScreen::FormatSpellCardInfo()
{
    i32 spellCardNumber;
    i32 i;
    i32 totalAttempts;
    char commentLine2[128];
    char commentLine1[128];

    if (this->currentScreenState == TitleCurrentScreenState_Ready && this->spellCardInfoRevealCountdown == 0)
        return;

    spellCardNumber = g_SpellcardNumbersPerStage[g_GameManager.currentStage][this->cursor];
    totalAttempts = g_GameManager.catkData[spellCardNumber].spellPracticeHistory.attempts[SHOT_ALL] +
                    g_GameManager.catkData[spellCardNumber].inGameHistory.attempts[SHOT_ALL];

    if (this->currentScreenState == TitleCurrentScreenState_Init || this->spellCardInfoRevealCountdown == 11)
    {
        const char *name = totalAttempts == 0
            ? EnglishTranslation::Text("spellpractice.owner_unknown", "\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48")
            : EnglishTranslation::SpellName(spellCardNumber, g_GameManager.catkData[spellCardNumber].spellName);
        g_AnmManager->DrawTextLeft(&this->spellCardInfoVms[0], COLOR_TEXT_WHITE, 0,
            EnglishTranslation::Text("spellpractice.number_name", "\x82\x6D\x82\x8F\x81\x44%s\x81\x40\x81\x40%s"),
            ConvertToFullWidthDigits(spellCardNumber + 1, 3), name);
    }

    if (this->currentScreenState == TitleCurrentScreenState_Init || this->spellCardInfoRevealCountdown == 9)
    {
        i32 difficulty = Spellcard::GetDifficultyFromSpellCard(spellCardNumber);
        const char *owner = totalAttempts == 0
            ? EnglishTranslation::Text("spellpractice.owner_unknown", "\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48")
            : EnglishTranslation::SpellOwner(spellCardNumber, g_GameManager.catkData[spellCardNumber].spellOwnerName);
        const char *difficultyName = EnglishTranslation::Indexed("spelldifficulty.", difficulty,
                                                                 g_TitleSpellDifficultyNames[difficulty]);
        const char *lastSuffix = EnglishTranslation::Text("spellpractice.last_suffix", "Last");
        g_AnmManager->DrawTextLeft(&this->spellCardInfoVms[1], COLOR_TEXT_WHITE, 0,
            EnglishTranslation::Text("spellpractice.owner_format", "\x8E\x67\x97\x70\x8E\xD2  %s\x81\x40\x81\x40%s %s"),
            owner, difficultyName, Spellcard::IsLastSpell(spellCardNumber) ? lastSuffix : " ");
    }

    if (this->currentScreenState == TitleCurrentScreenState_Init)
    {
        g_AnmManager->DrawTextLeft(&this->spellCardInfoVms[2], COLOR_TEXT_WHITE, 0,
            EnglishTranslation::Text("spellpractice.capture_all_format", TH_TITLE_SPELL_CAPTURE_ALL_FORMAT),
            ResultScreen::GetCharacterName(g_GameManager.shotType));
    }

    if (Spellcard::GetDifficultyFromSpellCard(spellCardNumber) <= EXTRA)
    {
        if (!g_GameManager.catkData[spellCardNumber].AttemptedAny(SHOT_ALL))
        {
            if (this->currentScreenState == TitleCurrentScreenState_Init || this->spellCardInfoRevealCountdown == 7)
                g_AnmManager->DrawTextLeft(&this->spellCardInfoVms[3], COLOR_TEXT_WHITE, 0,
                    "\x81\x40\x81\x40---/---(---/---)[--------]\x81\x40\x81\x40---/---(---/---)[--------]");
        }
        else if (this->currentScreenState == TitleCurrentScreenState_Init || this->spellCardInfoRevealCountdown == 7)
        {
            g_AnmManager->DrawTextLeft(&this->spellCardInfoVms[3], COLOR_TEXT_WHITE, 0,
                "\x81\x40\x81\x40%3d/%3d(%3d/%3d)[%.8d]\x81\x40\x81\x40%3d/%3d(%3d/%3d)[%.8d]",
                g_GameManager.catkData[spellCardNumber].spellPracticeHistory.captures[g_GameManager.shotType],
                g_GameManager.catkData[spellCardNumber].spellPracticeHistory.attempts[g_GameManager.shotType],
                g_GameManager.catkData[spellCardNumber].inGameHistory.captures[g_GameManager.shotType],
                g_GameManager.catkData[spellCardNumber].inGameHistory.attempts[g_GameManager.shotType],
                g_GameManager.catkData[spellCardNumber].spellPracticeHistory.maxBonus[g_GameManager.shotType],
                g_GameManager.catkData[spellCardNumber].spellPracticeHistory.captures[SHOT_ALL],
                g_GameManager.catkData[spellCardNumber].spellPracticeHistory.attempts[SHOT_ALL],
                g_GameManager.catkData[spellCardNumber].inGameHistory.captures[SHOT_ALL],
                g_GameManager.catkData[spellCardNumber].inGameHistory.attempts[SHOT_ALL],
                g_GameManager.catkData[spellCardNumber].spellPracticeHistory.maxBonus[SHOT_ALL]);
        }
    }
    else
    {
        if (!g_GameManager.catkData[spellCardNumber].AttemptedAny(SHOT_ALL))
        {
            if (this->currentScreenState == TitleCurrentScreenState_Init || this->spellCardInfoRevealCountdown == 7)
                g_AnmManager->DrawTextLeft(&this->spellCardInfoVms[3], COLOR_TEXT_WHITE, 0,
                    "\x81\x40\x81\x40---/---(---/---)[--------]\x81\x40\x81\x40---/---(---/---)[--------]");
        }
        else if (this->currentScreenState == TitleCurrentScreenState_Init || this->spellCardInfoRevealCountdown == 7)
        {
            g_AnmManager->DrawTextLeft(&this->spellCardInfoVms[3], COLOR_TEXT_WHITE, 0,
                "\x81\x40\x81\x40%3d/%3d(---/---)[%.8d]\x81\x40\x81\x40%3d/%3d(---/---)[%.8d]",
                g_GameManager.catkData[spellCardNumber].spellPracticeHistory.captures[g_GameManager.shotType],
                g_GameManager.catkData[spellCardNumber].spellPracticeHistory.attempts[g_GameManager.shotType],
                g_GameManager.catkData[spellCardNumber].spellPracticeHistory.maxBonus[g_GameManager.shotType],
                g_GameManager.catkData[spellCardNumber].spellPracticeHistory.captures[SHOT_ALL],
                g_GameManager.catkData[spellCardNumber].spellPracticeHistory.attempts[SHOT_ALL],
                g_GameManager.catkData[spellCardNumber].spellPracticeHistory.maxBonus[SHOT_ALL]);
        }
    }

    if (this->currentScreenState == TitleCurrentScreenState_Init)
        g_AnmManager->DrawTextLeft(&this->spellCardInfoVms[4], COLOR_TEXT_WHITE, 0,
            EnglishTranslation::Text("spellpractice.comment_title", "\x83\x4A\x81\x5B\x83\x68\x82\xCC\x95\xE2\x91\xAB"));

    if (this->currentScreenState == TitleCurrentScreenState_Init || this->spellCardInfoRevealCountdown == 5)
    {
        if (!g_GameManager.catkData[spellCardNumber].AttemptedAny(SHOT_ALL) &&
            spellCardNumber >= SPELLCARD_LAST_WORD_START - 1 && spellCardNumber <= SPELLCARD_LW_YUKARI &&
            !g_GameManager.IsLastWordSpellCardAttempted(spellCardNumber))
        {
            i32 conditionIndex = spellCardNumber - (SPELLCARD_LAST_WORD_START - 1);
            g_AnmManager->DrawTextLeft(&this->spellCardInfoVms[5], COLOR_TEXT_WHITE, 0,
                EnglishTranslation::Indexed("lwcond1.", conditionIndex, g_TitleLastWordCommentFormats[conditionIndex].format1),
                g_TitleLastWordCommentFormats[conditionIndex].args1[0] + 1, g_TitleLastWordCommentFormats[conditionIndex].args1[1] + 1,
                g_TitleLastWordCommentFormats[conditionIndex].args1[2] + 1, g_TitleLastWordCommentFormats[conditionIndex].args1[3] + 1,
                g_TitleLastWordCommentFormats[conditionIndex].args1[4] + 1);
        }
        else
        {
            memset(commentLine1, 0, sizeof(commentLine1));
            memcpy(commentLine1, g_GameManager.catkData[spellCardNumber].spellCommentLine1, 64);
            const char *comment1 = g_GameManager.catkData[spellCardNumber].spellPracticeHistory.captures[SHOT_ALL] == 0
                ? EnglishTranslation::Text("spellpractice.comment_hidden", "\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48")
                : EnglishTranslation::SpellCommentLine(spellCardNumber, 0, commentLine1);
            g_AnmManager->DrawTextLeft(&this->spellCardInfoVms[5], COLOR_TEXT_WHITE, 0, "%s", comment1);
        }
    }

    if (this->currentScreenState == TitleCurrentScreenState_Init || this->spellCardInfoRevealCountdown == 3)
    {
        if (!g_GameManager.catkData[spellCardNumber].AttemptedAny(SHOT_ALL) &&
            spellCardNumber >= SPELLCARD_LAST_WORD_START - 1 && spellCardNumber <= SPELLCARD_LW_YUKARI &&
            !g_GameManager.IsLastWordSpellCardAttempted(spellCardNumber))
        {
            i32 conditionIndex = spellCardNumber - (SPELLCARD_LAST_WORD_START - 1);
            g_AnmManager->DrawTextLeft(&this->spellCardInfoVms[6], COLOR_TEXT_WHITE, 0,
                EnglishTranslation::Indexed("lwcond2.", conditionIndex, g_TitleLastWordCommentFormats[conditionIndex].format2),
                g_TitleLastWordCommentFormats[conditionIndex].args2[0] + 1, g_TitleLastWordCommentFormats[conditionIndex].args2[1] + 1,
                g_TitleLastWordCommentFormats[conditionIndex].args2[2] + 1, g_TitleLastWordCommentFormats[conditionIndex].args2[3] + 1,
                g_TitleLastWordCommentFormats[conditionIndex].args2[4] + 1);
        }
        else
        {
            memset(commentLine2, 0, sizeof(commentLine2));
            memcpy(commentLine2, g_GameManager.catkData[spellCardNumber].spellCommentLine2, 64);
            const char *comment2 = g_GameManager.catkData[spellCardNumber].spellPracticeHistory.captures[SHOT_ALL] == 0
                ? EnglishTranslation::Text("spellpractice.comment_hidden", "\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48\x81\x48")
                : EnglishTranslation::SpellCommentLine(spellCardNumber, 1, commentLine2);
            g_AnmManager->DrawTextLeft(&this->spellCardInfoVms[6], COLOR_TEXT_WHITE, 0, "%s", comment2);
        }
    }

    this->spellCardInfoVms[5].pos.x = 96.0f;
    this->spellCardInfoVms[6].pos.x = 96.0f;

    if (this->currentScreenState == TitleCurrentScreenState_Init || this->spellCardInfoRevealCountdown == 3)
    {
        for (i = 0; i < 7; i++)
            this->spellCardInfoVms[i].color1.a = 255;
    }

    if (this->spellCardInfoRevealCountdown != 0)
        this->spellCardInfoRevealCountdown--;
}
