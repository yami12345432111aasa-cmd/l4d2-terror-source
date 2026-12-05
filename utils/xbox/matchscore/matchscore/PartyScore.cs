using System;
using System.Collections.Generic;
using System.Text;

namespace MatchScore
{
    public enum TeamLayoutEnum
    {
        EMPTY,
        PL_1,
        PL_1_1,
        PL_2,
        PL_1_1_1,
        PL_2_1,
        PL_3,
        PL_1_1_1_1,
        PL_2_1_1,
        PL_2_2,
        PL_3_1,
        PL_4,

        ERROR
    }

    class PartyScore
    {
        const int kBadScore = 10000;

        public static PartyScore sPartyScore = new PartyScore();

        enum JoinType
        {
            SURVIVOR,
            INFECTED,
            SPLIT,
        }

        int[] mPartyLayoutEffectiveness = new int[(int)TeamLayoutEnum.PL_4+1];

        int [,,] mScore = new int[(int)TeamLayoutEnum.PL_4+1,(int)TeamLayoutEnum.PL_4+1,7];
        int mVersion;

        public int Version
        {
            get
            {
                return mVersion;
            }
            set
            {
                mVersion = value;
            }
        }

        PartyScore()
        {
            mVersion = 1;
            for(int i = 0; i <= (int)TeamLayoutEnum.PL_4; ++i)
            {
                mPartyLayoutEffectiveness[i] = i;
            }
        }

        public void SetScore(TeamLayoutEnum survivorLayout, TeamLayoutEnum infectedLayout, int partySize, int score)
        {
            mScore[(int)survivorLayout, (int)infectedLayout, (int)partySize - 1] = score;
        }

        public int GetScore(TeamLayoutEnum survivorLayout, TeamLayoutEnum infectedLayout, int partySize)
        {
            return mScore[(int)survivorLayout, (int)infectedLayout, (int)partySize - 1];
        }

        public int PartyLayoutEffectiveness(TeamLayoutEnum layout)
        {
            return mPartyLayoutEffectiveness[(int)layout];
        }

        public void SetPartyLayoutEffectiveness(TeamLayoutEnum layout, int value)
        {
            mPartyLayoutEffectiveness[(int)layout] = value;
        }

        public void ComputeScores()
        {
            for (TeamLayoutEnum survivorLayout = TeamLayoutEnum.EMPTY; survivorLayout <= TeamLayoutEnum.PL_4; ++survivorLayout)
            {
                for (TeamLayoutEnum infectedLayout = TeamLayoutEnum.EMPTY; infectedLayout <= TeamLayoutEnum.PL_4; ++infectedLayout)
                {
                    Team survivors = new Team(survivorLayout);
                    Team infected = new Team(infectedLayout);
                    for (int partySize = 1; partySize < 8; ++partySize)
                    {
                        Party joiningParty = new Party(partySize);
                        int bestScore = kBadScore;
                        for (JoinType joinType = JoinType.SURVIVOR; joinType <= JoinType.SPLIT; ++joinType)
                        {
                            Team testSuvivor;
                            Team testInfected;
                            int newScore = 0;
                            if (joinType == JoinType.SURVIVOR)
                            {
                                testInfected = infected.CreateCopy();
                                testSuvivor = survivors.CreateCopy();
                                testSuvivor.AddParty(joiningParty);
                            }
                            else if (joinType == JoinType.INFECTED)
                            {
                                testSuvivor = survivors.CreateCopy();
                                testInfected = infected.CreateCopy();
                                testInfected.AddParty(joiningParty);
                            }
                            else//split
                            {
                                newScore += 1000;//we hate solitting parties
                                testInfected = infected.CreateCopy();
                                testSuvivor = survivors.CreateCopy();
                                Party testSurvivorParty = new Party(0);
                                testSuvivor.AddParty(testSurvivorParty);
                                Party testInfectedParty = new Party(0);
                                testInfected.AddParty(testInfectedParty);
                                for (int i = 0; i < joiningParty.Size; ++i)
                                {
                                    if (testSuvivor.GetNumMembers() > testInfected.GetNumMembers())
                                        testInfectedParty.AddPlayer();
                                    else
                                        testSurvivorParty.AddPlayer();
                                }
                            }
                            if (!testSuvivor.IsValid())
                            {
                                continue;
                            }
                            if (!testInfected.IsValid())
                            {
                                continue;
                            }

                            newScore += (Math.Abs(testInfected.TeamEffectiveness() - testSuvivor.TeamEffectiveness())) * 10;
                            newScore += (8 - (testSuvivor.GetNumMembers() + testInfected.GetNumMembers()));
                            if (newScore < bestScore)
                                bestScore = newScore;
                        }
                        SetScore(survivorLayout,infectedLayout,partySize,bestScore);
                    }
                }
            }
        }
    }
}
