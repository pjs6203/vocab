// UI-free rules shared with the native regression tests.
typedef enum {
    SyncAccept, SyncSignIn, SyncWait, SyncReconnect, SyncProblem, SyncIgnore
} SyncDecision;

static inline SyncDecision decideSync(int currentSession, int visible, int validData,
                                      int loginGate, int interimPage) {
    if (!currentSession) return SyncIgnore;
    if (validData) return SyncAccept;
    if (loginGate || interimPage) {
        if (!visible) return SyncReconnect;
        return loginGate ? SyncSignIn : SyncWait;
    }
    return SyncProblem;
}
