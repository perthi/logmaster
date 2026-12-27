

#include "TestGLogApplication.h"
#include <utilities/GFileIOHandler.h>
#include <logging/GException.h>
#include <cmdline/GCommandLineArgument.h>
#include <cmdline/GArgumentDefinitions.h>
#include <utilities/GSystem.h>




void 
TestGLogApplication::SetUp()
{
    GCommon( ).DisableOutput( );
    g_cmdscan()->SetIgnoreStrayArgument(false);
    l->SetLogTarget("--target-file");    
}


void 
TestGLogApplication::TearDown()
{
   g_system()->rm(fValidCommands);
   g_system()->rm(fNotValidCommands);
   GCommon( ).EnableOutput();
}


TEST_F(TestGLogApplication, get_argument )
{
    EXPECT_NE(nullptr, g->GetArgument("-loglevel")  );
}



TEST_F(TestGLogApplication, command_name_whitespace)
{
    bool write = false;
    auto arg = std::make_shared<bool_arg>("-msc-ctrl-mode-write", &write, fgkMANDATORY);
    g->AddArgument(arg);

    EXPECT_EQ(0, g->SetOptional("  -msc-ctrl-mode-write"));
    EXPECT_TRUE(arg->IsOptional());

    const string padded = "\t -msc-ctrl-mode-write \r\n";
    EXPECT_EQ(0, g->SetMandatory(padded));
    EXPECT_TRUE(arg->IsMandatory());
    EXPECT_TRUE(g->IsMandatory(padded));
    EXPECT_FALSE(g->IsOptional(padded));
    EXPECT_EQ(arg, g->GetArgument(padded));
    EXPECT_TRUE(g->HasCommand(padded));

    EXPECT_EQ(0, g->SetOptional("-msc-ctrl-mode-write\f\v"));
    EXPECT_TRUE(g->IsOptional("-msc-ctrl-mode-write"));
    EXPECT_EQ("-msc-ctrl-mode-write", arg->GetCommand());
    EXPECT_FALSE(write);

    g->RemoveArgument(padded);
    EXPECT_FALSE(g->HasCommand("-msc-ctrl-mode-write"));
}


TEST_F(TestGLogApplication, unknown_command_names)
{
    ASSERT_EQ(0, g->SetMandatory("-loglevel"));
    for (const auto cmd : { "", " \t\n", " -unknown ", " -log ", " -log level ", " -Loglevel " })
    {
        SCOPED_TRACE(cmd);
        EXPECT_FALSE(g->HasCommand(cmd));
        EXPECT_EQ(nullptr, g->GetArgument(cmd));
        EXPECT_EQ(-1, g->SetMandatory(cmd));
        EXPECT_EQ(-1, g->SetOptional(cmd));
        EXPECT_TRUE(g->IsMandatory("-loglevel"));
    }
}


TEST_F(TestGLogApplication, prefer_exact_command_name)
{
    const auto original = g->GetArgument("-loglevel");
    auto padded = std::make_shared<bool_arg>(" -loglevel", nullptr);
    g->AddArgument(padded, eDUP_STRATEGY::REPLACE_DUPLICATE);

    EXPECT_EQ(original, g->GetArgument("-loglevel"));
    EXPECT_EQ(padded, g->GetArgument(" -loglevel"));
    g->RemoveArgument(" -loglevel");
    EXPECT_EQ(original, g->GetArgument(" -loglevel"));
}


TEST_F(TestGLogApplication, exact_blank_command_names)
{
    auto empty = std::make_shared<bool_arg>("", nullptr);
    auto blanks = std::make_shared<bool_arg>(" \t", nullptr);
    g->AddArgument(empty).AddArgument(blanks);

    EXPECT_EQ(empty, g->GetArgument(""));
    EXPECT_EQ(blanks, g->GetArgument(" \t"));
    EXPECT_EQ(nullptr, g->GetArgument("\n"));

    g->RemoveArgument(" \t");
    EXPECT_FALSE(g->HasCommand(" \t"));
    EXPECT_EQ(empty, g->GetArgument(""));
    g->RemoveArgument("");
    EXPECT_FALSE(g->HasCommand(""));
}


TEST_F(TestGLogApplication,   remove_argument )
{
    try
    {
        EXPECT_NE(nullptr, g->GetArgument("-loglevel"));
        size_t size_before = g->GetArguments().size();
        g->RemoveArgument("-loglevel");
        EXPECT_EQ(nullptr, g->GetArgument("-loglevel"));
        size_t size_after = g->GetArguments().size();
        EXPECT_EQ(size_after, size_before - 1);
    }
    catch (GException& e)
    {
        CERR << e.what() << ENDL;
        FAIL( );
    }
    catch (std::exception &e)
    {
        CERR << e.what() << ENDL;
        FAIL( );
    }
    catch (...)
    {
        CERR << "Unknown exception caught" << ENDL;
        FAIL();
    }

}



TEST_F(TestGLogApplication,  dummy)
{
    SUCCEED();
}

TEST_F(TestGLogApplication, cmdline_from_file)
{
    try
    {
        LPublisher::Instance( ).SetMode(ePUBLISH_MODE::SYNCHRONOUS);
        g_file( )->GFileIOHandler::Append(fValidCommands, "%s", " -loglevel --all -logtarget 0000 --target-file --target-stdout ");

        EXPECT_EQ(" -loglevel --all -logtarget 0000 --target-file --target-stdout ", g_file( )->ReadLastLine(fValidCommands));
        g_system( )->mkfile(fNotValidCommands);
        g_file( )->Append(fNotValidCommands, "%s", "gibberish");
        EXPECT_EQ("gibberish", g_file( )->ReadLastLine(fNotValidCommands));


        EXPECT_NO_THROW(new GLogApplication(GFileName_t(fValidCommands)));
        EXPECT_ANY_THROW(new GLogApplication(GFileName_t(fNotValidCommands)));

        new GLogApplication(GFileName_t(fValidCommands));
    }
    catch ( GException& e )
    {
        CERR << e.what( ) << ENDL;
        FAIL( );
    }
    catch ( std::exception& e )
    {
        CERR << e.what( ) << ENDL;
        FAIL( );
    }

}


TEST_F(TestGLogApplication, extra_arguments)
{
    double f1, f2, f3 = 0;
    std::shared_ptr < GArgument> arg1 = std::make_shared < GCommandLineArgument<double> > ("-fval1", &f1);
    std::shared_ptr < GArgument> arg2 = std::make_shared < GCommandLineArgument<double> > ("-fval2", &f2);
    std::shared_ptr < GArgument> arg3 = std::make_shared < GCommandLineArgument<double> > ("-fval3", &f3);

    arg_deque all_args = { arg1, arg2, arg3 };
    arg_deque   arg1_v = {arg1};

    // We expect an exception for both filenames because the files are empty (they are deleted in the tear down function)
    EXPECT_ANY_THROW( new  GLogApplication(GFileName_t(fValidCommands), &arg1_v));
    EXPECT_ANY_THROW( new GLogApplication(GFileName_t(fNotValidCommands), &arg1_v ) );

    g_file()->Append(fValidCommands, "%s", "-fval1 3.1415901");
    g_file()->Append(fNotValidCommands, "%s", "-nonexisting 3.14");

    EXPECT_NO_THROW( new GLogApplication(GFileName_t(fValidCommands),  &arg1_v ));
    EXPECT_NEAR(f1, 3.1415901, 0.001);
    g_system()->rm(fValidCommands);
    g_file()->Append(fValidCommands, "%s", "-fval1 3.1415901  -fval2  1.61803  -fval3  0.76422");
    EXPECT_NO_THROW(  new GLogApplication(GFileName_t(fValidCommands),  &all_args  ));
    EXPECT_NEAR(f1, 3.1415901, 0.0001);
    EXPECT_NEAR(f2, 1.61803, 0.0001);
    EXPECT_NEAR(f3, 0.76422, 0.0001);
}
