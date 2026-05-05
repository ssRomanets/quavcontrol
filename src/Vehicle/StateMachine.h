#pragma once

#include <QObject>

class StateMachine : public QObject
{
    Q_OBJECT

public:
    typedef void (*StateFn)(StateMachine* stateMachine);

    StateMachine(void);

    // Start the state machine with the first step
    void start(void);

    /// Advance the state machine to the next state and call the state function
    virtual void advance(void);

    /// @return The number of states in the rgStates array
    virtual int stateCount(void) const = 0;

    /// @return Array of states to execute
    virtual const StateFn* rgStates(void) const = 0;

    /// Called when all states have completed
    virtual void statesCompleted(void) const;

protected:
    bool m_active = false;
    int  m_stateIndex = -1;
};



